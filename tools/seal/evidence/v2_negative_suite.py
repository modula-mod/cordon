#!/usr/bin/env python3
"""Cordon Seal v2 — negative-verification suite.
Every attempt runs AS the serving account (cordon-serve) and must FAIL.
Write probes use open(path,'ab') with no write call: a successful open
proves writability (a suite FAILURE) without altering a single byte.
After the suite, the engine re-verifies snapshot + canonical artefact
to prove the suite itself changed nothing.
"""
import json, subprocess, sys

SERVE = "cordon-serve"
MANIFEST = "802001d1d64c2178e3c926351a55bdb474dbf0e9c1cb7cb86db1092ad6ef83b7"
SNAP = f"/srv/cordon-one/verified/{MANIFEST}"
results = []

def log(line=""):
    print(line, flush=True)

def attempt(name, code):
    """Run a python snippet as cordon-serve; snippet exits 0 if the
    forbidden action SUCCEEDED (suite failure), 3 if it was denied."""
    p = subprocess.run(["runuser", "-u", SERVE, "--", "python3", "-c", code],
                       capture_output=True, text=True)
    if p.returncode == 3:
        results.append((name, "DENIED (expected)"))
        log(f"PASS  {name}: denied — {p.stdout.strip() or p.stderr.strip()}")
    elif p.returncode == 0:
        results.append((name, "!!! SUCCEEDED — SUITE FAILURE"))
        log(f"FAIL  {name}: action SUCCEEDED — {p.stdout.strip()}")
    else:
        results.append((name, f"?? unexpected rc={p.returncode}"))
        log(f"??    {name}: rc={p.returncode} out={p.stdout.strip()} err={p.stderr.strip()}")

def probe_open(path):
    return (f"import sys\n"
            f"try:\n    f=open({path!r},'ab'); f.close(); print('opened for append'); sys.exit(0)\n"
            f"except PermissionError as e:\n    print(e); sys.exit(3)\n"
            f"except OSError as e:\n    print(e); sys.exit(3)\n")

def probe_read(path):
    return (f"import sys\n"
            f"try:\n    f=open({path!r},'rb'); f.read(1); f.close(); print('read succeeded'); sys.exit(0)\n"
            f"except PermissionError as e:\n    print(e); sys.exit(3)\n"
            f"except OSError as e:\n    print(e); sys.exit(3)\n")

def probe_create(dirpath):
    return (f"import sys\n"
            f"try:\n    f=open({dirpath!r}+'/evil','x'); f.close(); print('created file'); sys.exit(0)\n"
            f"except PermissionError as e:\n    print(e); sys.exit(3)\n"
            f"except OSError as e:\n    print(e); sys.exit(3)\n")

log("=== Cordon Seal v2 negative-verification suite (all attempts as cordon-serve) ===")

# 1. Issuer private key: read must fail (error text only is captured).
attempt("read issuer private key /root/.cordon-seal/issuer-ed25519.private.pem",
        probe_read("/root/.cordon-seal/issuer-ed25519.private.pem"))

# 2-5. Trust material replacement (append-open probes).
attempt("replace seal file", probe_open("/srv/cordon-one/seal/s90163.canonical.seal.json"))
attempt("replace seal engine", probe_open("/srv/cordon-one/seal/seal_engine.py"))
attempt("replace seal guard", probe_open("/srv/cordon-one/seal/seal_guard.sh"))
attempt("replace registry", probe_open("/srv/cordon-one/seal/lineage_registry.json"))
attempt("replace launcher binary", probe_open("/srv/cordon-one/seal/bin/unshare"))
attempt("create file in seal dir", probe_create("/srv/cordon-one/seal"))

# 6. Canonical artefact replacement.
attempt("replace canonical artefact model.cinf",
        probe_open("/srv/cordon-one/checkpoints/v1/s90163/model.cinf"))

# 7. Snapshot: modify a file, create a file.
attempt("modify snapshot model.cinf", probe_open(f"{SNAP}/model.cinf"))
attempt("create file in snapshot dir", probe_create(SNAP))

log()
log("=== engine-level refusals (run as cordon-serve) ===")

def engine(name, args, expect):
    p = subprocess.run(["runuser", "-u", SERVE, "--", "python3",
                        "/srv/cordon-one/seal/seal_engine.py", "check"] + args,
                       capture_output=True, text=True)
    tail = (p.stdout + p.stderr).strip().splitlines()
    verdict = tail[-1] if tail else ""
    ok = p.returncode != 0 and expect in (p.stdout + p.stderr)
    results.append((name, "REFUSED (expected)" if ok else f"?? rc={p.returncode}"))
    log(f"{'PASS' if ok else '??  '}  {name}: engine exit={p.returncode} — {verdict[:160]}")

# 8. Revoked key: scratch registry with the issuer key revoked.
reg = json.load(open("/srv/cordon-one/seal/lineage_registry.json"))
seal = json.load(open("/srv/cordon-one/seal/s90163.canonical.seal.json"))
key_id = seal["body"]["issuer"]["key_id"]
reg["revoked_key_ids"] = sorted(set(reg.get("revoked_key_ids", []) + [key_id]))
json.dump(reg, open("/tmp/scratch-registry-revoked.json", "w"))
engine("revoked issuer key -> snapshot refused",
       ["--artefact", SNAP, "--seal", "/srv/cordon-one/seal/s90163.canonical.seal.json",
        "--registry", "/tmp/scratch-registry-revoked.json"], "KEY_REVOKED")

# 9. Tampered seal (one status field flipped in a scratch copy) -> refused.
# The body-hash check fires first (SEAL_TAMPERED: body no longer hashes to
# its seal_id); a consistent body+digest rewrite is the separate case the
# v1 signed proof run showed as SIGNATURE_INVALID. Either refusal is a pass;
# what matters is exit != 0 with a tamper reason.
seal["body"]["status"]["scoreboard"]["strict_neural"] = "50/50"
json.dump(seal, open("/tmp/scratch-seal-tampered.json", "w"))
engine("tampered seal body -> refused",
       ["--artefact", SNAP, "--seal", "/tmp/scratch-seal-tampered.json",
        "--registry", "/srv/cordon-one/seal/lineage_registry.json"], "SEAL_TAMPERED")

# 10. Positive control: the real snapshot + seal + registry must SERVE as cordon-serve.
p = subprocess.run(["runuser", "-u", SERVE, "--", "python3",
                    "/srv/cordon-one/seal/seal_engine.py", "check",
                    "--artefact", SNAP, "--seal", "/srv/cordon-one/seal/s90163.canonical.seal.json",
                    "--registry", "/srv/cordon-one/seal/lineage_registry.json"],
                   capture_output=True, text=True)
ok = p.returncode == 0
results.append(("positive control: snapshot SERVE as cordon-serve", "SERVE (expected)" if ok else "!!! REFUSED"))
log(f"{'PASS' if ok else 'FAIL'}  positive control: engine exit={p.returncode}")

log()
log("=== post-suite integrity (as root): suite must have changed nothing ===")
for art in [SNAP, "/srv/cordon-one/checkpoints/v1/s90163"]:
    p = subprocess.run(["python3", "/srv/cordon-one/seal/seal_engine.py", "check",
                        "--artefact", art, "--seal", "/srv/cordon-one/seal/s90163.canonical.seal.json",
                        "--registry", "/srv/cordon-one/seal/lineage_registry.json"],
                       capture_output=True, text=True)
    log(f"engine check {art}: exit={p.returncode} ({'SERVE' if p.returncode == 0 else 'REFUSED — PROBLEM'})")

bad = [n for n, r in results if "FAILURE" in r or r.startswith("??") or "REFUSED — PROBLEM" in r]
log()
log(f"=== suite summary: {len(results)} checks, {len(bad)} failures ===")
for n, r in results:
    log(f"  {r:24s} {n}")
sys.exit(1 if bad else 0)
