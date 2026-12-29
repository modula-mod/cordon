#!/usr/bin/env python3
"""Cordon Seal — issuance tool.

Issues seal files bound to model artefacts (docs/v1/CORDON-SEAL.md).
A seal attests provenance, measured status and guardrails, hash-bound to
the artefact's manifest hash.

Issuance is mechanical, not discretionary: the tool computes the
artefact's manifest itself (recomputing every payload hash) and consults
the lineage registry. A canonical seal is issued ONLY for a manifest the
registry records as canonical. There is no override flag.
"""
import argparse
import hashlib
import json
import os
import sys
from datetime import datetime, timezone

SEAL_FORMAT = "cordon-seal/1"
REGISTRY_FORMAT = "cordon-seal-registry/1"
NON_PAYLOAD = {"SHA256SUMS.txt", "verified"}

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
            "name": "Matei Milea",
            "role": "Cordon Seal foundation issuance (agent, for Andrei)",
            "signature": None,
            "signature_note": (
                "Foundation seal — unsigned. Production issuance requires "
                "an Ed25519 issuer signature over the seal_id "
                "(docs/v1/CORDON-SEAL.md §7)."
            ),
        },
        "issued_at": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
        "prev_seal_sha256": prev,
    }
    seal = {"seal_id": seal_id_of(body), "body": body}
    os.makedirs(os.path.dirname(os.path.abspath(args.out)), exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as f:
        json.dump(seal, f, indent=2, ensure_ascii=False)
        f.write("\n")
    print(f"ISSUED {args.seal_class} seal for {profile['checkpoint']}")
    print(f"  manifest: {manifest}")
    print(f"  registry status: {status}")
    print(f"  seal_id:  {seal['seal_id']}")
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
