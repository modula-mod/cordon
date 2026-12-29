#!/usr/bin/env python3
"""Cordon Seal — issuance tool (cordon-seal/2, signed).

Issues seal files bound to model artefacts (docs/v1/CORDON-SEAL.md).
A seal attests provenance, measured status and guardrails, hash-bound to
the artefact's manifest hash, and — since format cordon-seal/2 — carries
an Ed25519 issuer signature over the canonical form of its body.

Issuance is mechanical, not discretionary: the tool computes the
artefact's manifest itself (recomputing every payload hash) and consults
the lineage registry. A canonical seal is issued ONLY for a manifest the
registry records as canonical. There is no override flag.

SIGNING AUTHORITY IS SEPARATE FROM THE SERVING PROCESS. This tool is an
operator-side step: it reads the issuer private key from a root-only
path outside the repo and outside the serving tree (default
/root/.cordon-seal/issuer-ed25519.private.pem, mode 0600). The serving
path never sees that key — the engine holds only the pinned public
verification key (docs/v1/CORDON-SEAL.md §7).
"""
import argparse
import base64
import hashlib
import json
import os
import stat
import sys
from datetime import datetime, timezone

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from cryptography.hazmat.primitives import serialization

SEAL_FORMAT = "cordon-seal/2"
REGISTRY_FORMAT = "cordon-seal-registry/1"
NON_PAYLOAD = {"SHA256SUMS.txt", "verified"}
DEFAULT_ISSUER_KEY = "/root/.cordon-seal/issuer-ed25519.private.pem"
ISSUER_NAME = "Matei Milea"
ISSUER_ROLE = "Cordon Seal issuer (agent, for Andrei)"

TERMS = {
    "canonical": (
        "May serve as a member of the canonical lineage, under this "
        "seal's guardrails and Bleed policy. The scoreboard row in this "
        "seal is the capability claim; the class is not."
    ),
    "experimental": (
        "Restricted mode only (seal engine): neural lane disabled for "
        "factual and arithmetic claims, neural output carries Bleed "
        "TESTING marks, presentation must banner EXPERIMENTAL. Never "
        "serves as proven."
    ),
}


class SealError(Exception):
    pass


class Refusal(SealError):
    """Issuance refused by rule (Lineage Doctrine), not by malfunction."""


def sha256_bytes(b):
    return hashlib.sha256(b).hexdigest()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def canonical_json(obj):
    return json.dumps(
        obj, sort_keys=True, separators=(",", ":"), ensure_ascii=False
    ).encode("utf-8")


def compute_manifest(artefact_dir, self_check=True):
    """Recompute per-file hashes and the manifest hash of an artefact.

    Manifest := sha256 of the canonical sums listing — the toolchain's
    own cold-verification identity (checkpoint.cor: the `verified` marker
    must equal sha256 of SHA256SUMS.txt), uniform across the V1, gate,
    ACE and atomic checkpoint generations.

    With self_check=True (issuance), any disagreement between the
    artefact's recorded sums and the recomputed hashes raises SealError:
    an artefact that fails its own paperwork is never sealed. With
    self_check=False (the engine), disagreements are collected and
    returned instead, so the engine can report tampering against the
    seal first.

    Returns (manifest_hash, [{"name", "sha256", "bytes"}, ...], self_errors).
    """
    if not os.path.isdir(artefact_dir):
        raise SealError(f"artefact directory not found: {artefact_dir}")
    present = {
        n
        for n in os.listdir(artefact_dir)
        if os.path.isfile(os.path.join(artefact_dir, n))
        and n not in NON_PAYLOAD
        and not n.endswith(".seal.json")
    }
    sums_path = os.path.join(artefact_dir, "SHA256SUMS.txt")
    recorded = []
    raw_sums = None
    if os.path.exists(sums_path):
        with open(sums_path, "rb") as f:
            raw_sums = f.read()
        for line in raw_sums.decode("utf-8").splitlines():
            if not line.strip():
                continue
            digest, _, name = line.partition("  ")
            recorded.append((name.strip(), digest.strip()))
    if recorded:
        order = [n for n, _ in recorded]
        if set(order) != present:
            raise SealError(
                "payload set mismatch: SHA256SUMS.txt lists "
                f"{sorted(order)}, directory holds {sorted(present)}"
            )
    else:
        order = sorted(present)
    rec = dict(recorded)
    files = []
    self_errors = []
    for name in order:
        path = os.path.join(artefact_dir, name)
        if not os.path.isfile(path):
            raise SealError(f"artefact file listed in SHA256SUMS.txt is missing: {name}")
        digest = sha256_file(path)
        if name in rec and rec[name] != digest:
            msg = (
                f"artefact fails its own SHA256SUMS.txt: {name} "
                f"(recorded {rec[name]}, recomputed {digest})"
            )
            if self_check:
                raise SealError(msg)
            self_errors.append(msg)
        files.append(
            {"name": name, "sha256": digest, "bytes": os.path.getsize(path)}
        )
    listing = "".join(f"{f['sha256']}  {f['name']}\n" for f in files).encode("utf-8")
    if raw_sums is not None and listing != raw_sums:
        msg = "reconstructed sums listing is not byte-identical to SHA256SUMS.txt"
        if self_check:
            raise SealError(msg)
        self_errors.append(msg)
    return sha256_bytes(listing), files, self_errors


def load_registry(path):
    with open(path, encoding="utf-8") as f:
        reg = json.load(f)
    if reg.get("registry_format") != REGISTRY_FORMAT:
        raise SealError(f"bad registry format in {path}")
    return reg


def registry_entry(reg, manifest):
    for entry in reg.get("entries", []):
        if entry.get("manifest_sha256") == manifest:
            return entry
    return None


def seal_id_of(body):
    return sha256_bytes(canonical_json(body))


def load_issuer_key(path):
    """Load the issuer Ed25519 private key from a root-only path.

    The key must be a file with no group/other permission bits. It is
    loaded in this operator-side process only; it is never copied into
    the repo, the seal, or the serving tree, and never printed.
    """
    if not os.path.isfile(path):
        raise SealError(
            f"issuer private key not found at {path} — signing happens in "
            "the operator context only (docs/v1/CORDON-SEAL.md §7)"
        )
    mode = stat.S_IMODE(os.stat(path).st_mode)
    if mode & 0o077:
        raise SealError(
            f"issuer private key at {path} has mode {oct(mode)} — it must "
            "be root-only (0600); refusing to sign with an exposed key"
        )
    with open(path, "rb") as f:
        pem = f.read()
    try:
        key = serialization.load_pem_private_key(pem, password=None)
    except Exception as e:
        raise SealError(f"issuer private key at {path} does not load: {e}")
    if not isinstance(key, Ed25519PrivateKey):
        raise SealError(f"issuer key at {path} is not an Ed25519 key")
    return key


def key_id_of(private_key):
    raw = private_key.public_key().public_bytes(
        serialization.Encoding.Raw, serialization.PublicFormat.Raw
    )
    return hashlib.sha256(raw).hexdigest()


def issue(args):
    manifest, files, _ = compute_manifest(args.artefact)
    reg = load_registry(args.registry)
    entry = registry_entry(reg, manifest)
    status = entry["status"] if entry else "unregistered"

    if status == "quarantined":
        raise Refusal(
            f"manifest {manifest} is recorded QUARANTINED — quarantined "
            "artefacts receive no seal of any class (Lineage Doctrine)"
        )
    if args.seal_class == "canonical" and status != "canonical":
        raise Refusal(
            f"canonical seal refused: manifest {manifest} has registry "
            f"status '{status}', not 'canonical'. Canonical seals follow "
            "the recorded lineage, never the request (Lineage Doctrine: "
            "the canonical lineage advances only on demonstrated "
            "improvement and approval). No override exists."
        )

    key_path = args.issuer_key or os.environ.get(
        "CORDON_SEAL_ISSUER_KEY", DEFAULT_ISSUER_KEY
    )
    issuer_key = load_issuer_key(key_path)
    key_id = key_id_of(issuer_key)

    with open(args.profile, encoding="utf-8") as f:
        profile = json.load(f)

    prev = None
    if os.path.exists(args.out):
        try:
            with open(args.out, encoding="utf-8") as f:
                prev = json.load(f).get("seal_id")
        except Exception:
            prev = None

    body = {
        "seal_format": SEAL_FORMAT,
        "seal_class": args.seal_class,
        "artefact": {
            "checkpoint": profile["checkpoint"],
            "manifest_sha256": manifest,
            "files": files,
            "params": profile["params"],
            "training_tokens": profile["training_tokens"],
        },
        "lineage": {
            "name": profile["lineage"],
            "parent": profile["parent"],
            "registry_status_at_issuance": status,
        },
        "status": profile["status"],
        "bleed_policy": profile["bleed_policy"],
        "guardrails": profile["guardrails"],
        "terms": TERMS[args.seal_class],
        "issuer": {
            "name": ISSUER_NAME,
            "role": ISSUER_ROLE,
            "key_id": key_id,
            "signature_note": (
                "Signed seal (cordon-seal/2): the Ed25519 issuer "
                "signature over the canonical form of this body is "
                "carried in the seal envelope's `signature` block and "
                "verified by the engine against its pinned trusted key "
                "(docs/v1/CORDON-SEAL.md §7)."
            ),
        },
        "issued_at": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "prev_seal_sha256": prev,
    }
    sid = seal_id_of(body)
    signature = issuer_key.sign(canonical_json(body))
    seal = {
        "seal_id": sid,
        "body": body,
        "signature": {
            "algorithm": "Ed25519",
            "key_id": key_id,
            "value": base64.b64encode(signature).decode(),
        },
    }
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as f:
        json.dump(seal, f, indent=2, ensure_ascii=False)
        f.write("\n")
    print(f"ISSUED {args.seal_class} seal for {profile['checkpoint']}")
    print(f"  manifest: {manifest}")
    print(f"  registry status: {status}")
    print(f"  seal_id:  {sid}")
    print(f"  signed:   Ed25519, key_id {key_id}")
    print(f"  written:  {args.out}")
    return 0


def main():
    ap = argparse.ArgumentParser(description="Cordon Seal issuance tool")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("issue")
    p.add_argument("--artefact", required=True)
    p.add_argument("--class", dest="seal_class", choices=["canonical", "experimental"], required=True)
    p.add_argument("--profile", required=True)
    p.add_argument("--registry", required=True)
    p.add_argument("--out", required=True)
    p.add_argument("--issuer-key", default=None,
                   help="path to the issuer Ed25519 private key (operator "
                        "context only; default $CORDON_SEAL_ISSUER_KEY or "
                        + DEFAULT_ISSUER_KEY + ")")
    args = ap.parse_args()
    try:
        if args.cmd == "issue":
            return issue(args)
    except Refusal as e:
        print(f"REFUSED: {e}", file=sys.stderr)
        return 3
    except SealError as e:
        print(f"ERROR: {e}", file=sys.stderr)
        return 1
    return 1


if __name__ == "__main__":
    sys.exit(main())
