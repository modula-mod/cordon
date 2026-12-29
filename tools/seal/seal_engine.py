#!/usr/bin/env python3
"""Cordon Seal engine — load-time verification and enforcement.

Recomputes everything and trusts nothing in the seal file
(docs/v1/CORDON-SEAL.md §6). Emits a JSON verdict:

  SERVE     (exit 0)  valid canonical seal — serve under its guardrails
  RESTRICTED(exit 2)  valid experimental seal — restricted mode only
  REFUSE    (exit 3)  no valid seal — the artefact does not serve

No valid seal means the artefact is UNKNOWN, and UNKNOWN never serves
as PROVEN.
"""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from seal_tool import SealError, compute_manifest, load_registry, registry_entry, seal_id_of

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

    reg = load_registry(args.registry)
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
        }
        return verdict(
            "SERVE", None,
            "canonical seal verifies against the artefact and the registry; serve under the seal's guardrails",
            seal_id=claimed_id,
            checkpoint=art.get("checkpoint"),
            policy=policy,
        )
    if seal_class == "experimental":
        policy = dict(RESTRICTED_POLICY)
        policy["seal_guardrails"] = body.get("guardrails")
        policy["bleed_policy"] = body.get("bleed_policy")
        return verdict(
            "RESTRICTED", None,
            "experimental seal verifies; the artefact may load in restricted mode only and never serves as proven",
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
