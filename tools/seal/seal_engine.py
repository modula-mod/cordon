#!/usr/bin/env python3
"""Cordon Seal engine — load-time verification and enforcement.

Recomputes everything and trusts nothing in the seal file
(docs/v1/CORDON-SEAL.md §6). Emits a JSON verdict:

  SERVE     (exit 0)  valid signed canonical seal — serve under guardrails
  RESTRICTED(exit 2)  valid signed experimental seal — restricted mode only
  REFUSE    (exit 3)  no valid seal — the artefact does not serve

Authority comes from the Ed25519 issuer signature, verified against the
TRUSTED VERIFICATION KEY(S) PINNED BELOW — in this file, in the repo,
never read from the seal itself. The issuer private key is never present
in, readable by, or reachable from this process: signing happens in a
separate operator context (seal_tool.py; docs/v1/CORDON-SEAL.md §7).
An unsigned seal (format cordon-seal/1) is an integrity record only: it
establishes no authority and this engine refuses it (SIGNATURE_MISSING).

No valid seal means the artefact is UNKNOWN, and UNKNOWN never serves
as PROVEN.
"""
import argparse
import base64
import json
import os
import sys

from cryptography.exceptions import InvalidSignature
from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PublicKey

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from seal_tool import (
    SealError,
    canonical_json,
    compute_manifest,
    load_registry,
    registry_entry,
    seal_id_of,
)

# ---------------------------------------------------------------------
# TRUSTED VERIFICATION KEYS — pinned in the engine.
#
# key_id := sha256 of the raw Ed25519 public key. Re-pinning (key
# rotation) is a deliberate code change to this table plus redeployment
# of the engine, per the rotation procedure in docs/v1/CORDON-SEAL.md
# §7. A key listed in the registry's `revoked_key_ids` is refused even
# while it remains pinned here (compromise response: revoke first,
# re-pin at leisure).
#
# The corresponding private key lives ONLY in the operator context at
# /root/.cordon-seal/issuer-ed25519.private.pem (root-only, 0600),
# outside the repo and outside the serving tree. It is not referenced
# by this file, the service unit, or the serving environment.
# ---------------------------------------------------------------------
TRUSTED_KEYS = {
    "6853ebf898f00d55b5e211e174baa258593106752d784ce0fbd822fb09edfed3":
        "quMFOzOejcabCmuYnt28haAu/UiujtIBuYG6ROo5eSo=",
}

# Restricted mode is engine-defined and uniform for every experimental
# seal (spec §6). A seal's own guardrails travel with the verdict as well;
# where they are stricter, the stricter reading is the serving path's duty.
RESTRICTED_POLICY = {
    "mode": "restricted",
    "lanes": {
        "neural_free": "disabled-for-factual-and-arithmetic-claims",
        "tool_assisted_aki": "permitted",
        "retrieval_pandora": "permitted",
    },
    "claims": {
        "arithmetic": "AKI execution only; bare neural arithmetic is not served",
        "factual": "tool-assisted or Bleed PROVEN only; neural factual output must be marked TESTING",
        "missing_premise": "abstain",
    },
    "presentation": {
        "status_banner": "EXPERIMENTAL artefact — not sealed as proven; neural output carries Bleed TESTING marks"
    },
}


def verdict(v, reason, detail, seal_id=None, checkpoint=None, policy=None):
    out = {
        "verdict": v,
        "reason": reason,
        "detail": detail,
        "seal_id": seal_id,
        "checkpoint": checkpoint,
        "policy": policy,
    }
    print(json.dumps(out, indent=2, ensure_ascii=False))
    return {"SERVE": 0, "RESTRICTED": 2, "REFUSE": 3}[v]


def check_signature(seal, body, reg):
    """Verify the envelope signature. Returns (ok, reason, detail, key_id).

    Order matters: revocation is reported before validity, so a seal
    under a revoked key reads as revoked even if its signature is fine.
    """
    sig = seal.get("signature")
    checkpoint = body.get("artefact", {}).get("checkpoint")
    if not isinstance(sig, dict) or not sig.get("value") or not sig.get("key_id"):
        return (
            False, "SIGNATURE_MISSING",
            "seal carries no issuer signature — an unsigned seal is an "
            "integrity record only and establishes no authority "
            "(docs/v1/CORDON-SEAL.md §7)",
            None,
        )
    if sig.get("algorithm") != "Ed25519":
        return (
            False, "SIGNATURE_INVALID",
            f"signature algorithm '{sig.get('algorithm')}' is not Ed25519",
            sig.get("key_id"),
        )
    key_id = sig["key_id"]
    if key_id in reg.get("revoked_key_ids", []):
        return (
            False, "KEY_REVOKED",
            f"issuer key {key_id} is recorded in the registry's "
            "revoked_key_ids — every seal under this key is refused, "
            "whatever its signature (docs/v1/CORDON-SEAL.md §7)",
            key_id,
        )
    pinned = TRUSTED_KEYS.get(key_id)
    if pinned is None:
        return (
            False, "SIGNATURE_UNTRUSTED_KEY",
            f"issuer key {key_id} is not among the verification keys "
            "pinned in the engine — a seal cannot bring its own trust",
            key_id,
        )
    try:
        pub = Ed25519PublicKey.from_public_bytes(base64.b64decode(pinned))
        pub.verify(base64.b64decode(sig["value"]), canonical_json(body))
    except InvalidSignature:
        return (
            False, "SIGNATURE_INVALID",
            "Ed25519 signature does not verify over the canonical form "
            "of the seal body under the pinned trusted key — the body "
            "was rewritten after signing, or signed by another key",
            key_id,
        )
    except Exception as e:
        return (False, "SIGNATURE_INVALID", f"signature does not parse: {e}", key_id)
    return (True, None, "signature verified under pinned key " + key_id, key_id)


def check(args):
    if not os.path.exists(args.seal):
        return verdict(
            "REFUSE", "NO_SEAL",
            f"no seal file at {args.seal} — an unsealed artefact is UNKNOWN and never serves as proven",
        )
    try:
        with open(args.seal, encoding="utf-8") as f:
            seal = json.load(f)
        body = seal["body"]
        claimed_id = seal["seal_id"]
    except Exception as e:
        return verdict("REFUSE", "SEAL_UNREADABLE", f"seal file does not parse: {e}")

    if seal_id_of(body) != claimed_id:
        return verdict(
            "REFUSE", "SEAL_TAMPERED",
            "seal body does not hash to its seal_id — a field was edited after issuance",
            seal_id=claimed_id,
            checkpoint=body.get("artefact", {}).get("checkpoint"),
        )

    try:
        reg = load_registry(args.registry)
    except Exception as e:
        return verdict("REFUSE", "REGISTRY_UNREADABLE", f"registry does not load: {e}",
                       seal_id=claimed_id)

    ok, reason, detail, key_id = check_signature(seal, body, reg)
    if not ok:
        return verdict(
            "REFUSE", reason, detail,
            seal_id=claimed_id,
            checkpoint=body.get("artefact", {}).get("checkpoint"),
        )
    sig_info = {"verified": True, "key_id": key_id, "algorithm": "Ed25519"}

    try:
        manifest, files, self_errors = compute_manifest(args.artefact, self_check=False)
    except SealError as e:
        return verdict("REFUSE", "ARTEFACT_UNVERIFIABLE", str(e), seal_id=claimed_id)

    art = body.get("artefact", {})
    if manifest != art.get("manifest_sha256"):
        return verdict(
            "REFUSE", "ARTEFACT_TAMPERED",
            f"artefact manifest recomputed as {manifest}, seal binds "
            f"{art.get('manifest_sha256')} — the artefact bytes differ from what was sealed",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
        )
    sealed_files = {f["name"]: f["sha256"] for f in art.get("files", [])}
    actual_files = {f["name"]: f["sha256"] for f in files}
    if sealed_files != actual_files:
        return verdict(
            "REFUSE", "ARTEFACT_TAMPERED",
            "per-file hashes differ from the seal's bound file list",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
        )
    if self_errors:
        return verdict(
            "REFUSE", "ARTEFACT_UNVERIFIABLE",
            "artefact matches the seal but fails its own SHA256SUMS.txt: "
            + "; ".join(self_errors),
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
        )

    if claimed_id in reg.get("revoked_seal_ids", []):
        return verdict(
            "REFUSE", "SEAL_REVOKED",
            "this seal_id is recorded in the registry's revocation list",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
        )
    entry = registry_entry(reg, manifest)
    status = entry["status"] if entry else "unregistered"
    if status == "quarantined":
        return verdict(
            "REFUSE", "QUARANTINED",
            "the registry records this manifest as quarantined — it does not serve under any seal",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
        )
    seal_class = body.get("seal_class")
    if seal_class == "canonical" and status != "canonical":
        return verdict(
            "REFUSE", "LINEAGE_NOT_CANONICAL",
            f"seal claims canonical but the registry records status '{status}' — the registry outranks the seal",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
        )

    if seal_class == "canonical":
        policy = {
            "mode": "serve-under-guardrails",
            "guardrails": body.get("guardrails"),
            "bleed_policy": body.get("bleed_policy"),
            "terms": body.get("terms"),
            "signature": sig_info,
        }
        return verdict(
            "SERVE", None,
            "signed canonical seal verifies (signature, artefact hashes, registry); serve under the seal's guardrails",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
            policy=policy,
        )
    if seal_class == "experimental":
        policy = dict(RESTRICTED_POLICY)
        policy["seal_guardrails"] = body.get("guardrails")
        policy["bleed_policy"] = body.get("bleed_policy")
        policy["signature"] = sig_info
        return verdict(
            "RESTRICTED", None,
            "signed experimental seal verifies; the artefact may load in restricted mode only and never serves as proven",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
            policy=policy,
        )
    return verdict(
        "REFUSE", "UNKNOWN_SEAL_CLASS",
        f"seal_class '{seal_class}' is not recognised",
        seal_id=claimed_id,
        checkpoint=art.get("checkpoint"),
    )


def main():
    ap = argparse.ArgumentParser(description="Cordon Seal engine (load-time enforcement)")
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("check")
    p.add_argument("--artefact", required=True)
    p.add_argument("--seal", required=True)
    p.add_argument("--registry", required=True)
    args = ap.parse_args()
    if args.cmd == "check":
        return check(args)
    return 1


if __name__ == "__main__":
    sys.exit(main())
