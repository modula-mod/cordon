#!/usr/bin/env python3
"""tools/ace/ace_loop.py — ACE loop driver (the closed loop, as a tool).

One iteration:
  1. generate FRESH probe items (seeded by the iteration nonce — probes
     are never trained on and never reused across iterations);
  2. probe the lineage head -> per-family/per-level scores;
  3. profile the weakness -> mix plan (ace_profile.py);
  4. generate the stress mix from the plan (+ admitted teacher items);
  5. contamination diff vs the sealed gate sets + certification forms,
     and value-disjointness of mix vs this iteration's probes
     (ace_diff.py) — a collision aborts the iteration, nothing trains;
  6. train ONE bounded burst from a COPY discipline: the burst tool reads
     the head checkpoint read-only and freezes a NEW checkpoint dir
     (ace_model.cor burst; grad-accum 16, LR <= 2e-4, durable, verified);
  7. probe the burst checkpoint on the SAME fresh probes;
  8. lineage decision (Lineage Doctrine, Andrei 2026-12-29): the burst
     advances the canonical lineage ONLY if no family regresses past its
     floor — post acc < pre acc - 0.10, or a family at >= 0.50 falling
     below 0.50 — and the overall drop is <= 0.05. Otherwise the burst
     checkpoint is moved to quarantine/ with the reason recorded, and
     the lineage does not advance through it.

State: <workdir>/ace_state.json — lineage chain (dir + manifest hash +
parent), quarantine record, iteration history. Phase B drives this tool;
its interface is this CLI plus that state file.

Usage:
  ace_loop.py init --src CKPTDIR --workdir runs/ace
  ace_loop.py iterate --workdir runs/ace --steps 240 --lr 0.0001 \
      --mix-total 512 --per-level 6 [--teacher admitted.tsv]
Env: ACE_BIN (default /root/cordon-ace/build/ace-model),
     ACE_CWD (default /workspace/cordon-one-v1 — the tokeniser workspace),
     ACE_GATE_DIR (default /root/cordon-diagnosis/runs/v2gate),
     ACE_CERT_DIR (default <repo>/tools/certification/forms).
"""
import argparse, json, os, shutil, subprocess, sys

HERE = __file__.rsplit("/", 1)[0]
BIN = os.environ.get("ACE_BIN", "/root/cordon-ace/build/ace-model")
# ace_diff was ported to Cordon in Language Programme Phase A
# (tools/ace/ace_diff.cor); the loop now calls the built binary.
ACE_DIFF_BIN = os.environ.get("ACE_DIFF_BIN", "/root/cordon-ace/build/ace_diff")
# ace_gen was ported to Cordon in Language Programme Phase B
# (tools/ace/ace_gen.cor); the loop calls the built binary.
ACE_GEN_BIN = os.environ.get("ACE_GEN_BIN", "/root/cordon-ace/build/ace_gen")
ACE_PROFILE_BIN = os.environ.get("ACE_PROFILE_BIN", "/root/cordon-ace/build/ace_profile")
CWD = os.environ.get("ACE_CWD", "/workspace/cordon-one-v1")
GATE_DIR = os.environ.get("ACE_GATE_DIR", "/root/cordon-diagnosis/runs/v2gate")
CERT_DIR = os.environ.get("ACE_CERT_DIR", "/root/cordon-ace/tools/certification/forms")

def run(cmd, cwd=None):
    print("+ " + " ".join(cmd))
    env = dict(os.environ)
    # Scheduling hygiene for the OpenMP burst/probe path (bit-identical
    # semantics; proof in docs/v1/TRAINING-THROUGHPUT.md): match the
    # thread pool to the agent slice's 8-vCPU quota instead of the
    # host's 12 hardware threads, and let idle threads sleep instead of
    # spin-burning shared quota. Export either variable to override.
    env.setdefault("OMP_NUM_THREADS", "8")
    env.setdefault("OMP_WAIT_POLICY", "PASSIVE")
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True, env=env)
    if r.stdout:
        print(r.stdout.rstrip())
    if r.stderr:
        print(r.stderr.rstrip(), file=sys.stderr)
    if r.returncode != 0:
        raise SystemExit("command failed (%d): %s" % (r.returncode, " ".join(cmd)))
    return r

def sha256_file(path):
    import hashlib
    h = hashlib.sha256()
    with open(path, "rb") as f:
        h.update(f.read())
    return h.hexdigest()

def manifest_sha(ckptdir):
    return sha256_file(os.path.join(ckptdir, "SHA256SUMS.txt"))

def cursor_step(ckptdir):
    with open(os.path.join(ckptdir, "cursor.txt"), encoding="utf-8") as f:
        lines = f.read().splitlines()
    return int(lines[1])

def load_state(workdir):
    with open(os.path.join(workdir, "ace_state.json"), encoding="utf-8") as f:
        return json.load(f)

def save_state(workdir, st):
    with open(os.path.join(workdir, "ace_state.json"), "w", encoding="utf-8") as f:
        json.dump(st, f, indent=1, sort_keys=True)

def profile_acc(scores_tsv, workdir, tag):
    prof = os.path.join(workdir, "profile-%s.json" % tag)
    plan = os.path.join(workdir, "plan-%s.json" % tag)
    run([ACE_PROFILE_BIN, scores_tsv,
         "--out", prof, "--plan", plan])
    with open(prof, encoding="utf-8") as f:
        return json.load(f), plan

def fam_table(pre, post):
    rows = []
    fams = sorted(set(pre["families"]) | set(post["families"]))
    for fam in fams:
        a = pre["families"].get(fam, {}).get("acc")
        b = post["families"].get(fam, {}).get("acc")
        rows.append((fam, a, b))
    return rows

def cmd_init(args):
    os.makedirs(args.workdir, exist_ok=True)
    st = {"lineage_head": args.src,
          "lineage": [{"dir": args.src, "manifest": manifest_sha(args.src),
                       "parent": None, "note": "external verified checkpoint (ACE init)"}],
          "quarantine": [], "iterations": []}
    save_state(args.workdir, st)
    print("ACE init: head=%s manifest=%s" % (args.src, st["lineage"][0]["manifest"]))

def cmd_iterate(args):
    st = load_state(args.workdir)
    idx = len(st["iterations"]) + 1
    itdir = os.path.join(args.workdir, "iter-%03d" % idx)
    os.makedirs(itdir, exist_ok=True)
    head = st["lineage_head"]
    base_step = cursor_step(head)
    seed_probe = 700000 + idx * 131
    seed_mix = 800000 + idx * 137

    probes = os.path.join(itdir, "probes.tsv")
    run([ACE_GEN_BIN, "probe",
         "--per-level", str(args.per_level), "--seed", str(seed_probe), "--out", probes])
    pre_scores = os.path.join(itdir, "scores-pre.tsv")
    run([BIN, "probe", os.path.join(head, "model.cinf"), probes, pre_scores], cwd=CWD)
    pre, plan = profile_acc(pre_scores, itdir, "pre")

    mix = os.path.join(itdir, "mix.tsv")
    run([ACE_GEN_BIN, "mix",
         "--plan", plan, "--total", str(args.mix_total),
         "--seed", str(seed_mix), "--out", mix, "--exclude", probes])
    if args.teacher:
        with open(mix, "a", encoding="utf-8") as f, open(args.teacher, encoding="utf-8") as t:
            f.write(t.read())
        print("appended teacher items from %s" % args.teacher)
    run([ACE_DIFF_BIN,
         "--gate-dir", GATE_DIR, "--cert-dir", CERT_DIR,
         "--candidate", mix, "--also", probes])

    burst = os.path.join(itdir, "burst")
    run([BIN, "burst", head, mix, burst, str(args.steps), str(args.lr),
         str(seed_mix), str(base_step)], cwd=CWD)
    post_scores = os.path.join(itdir, "scores-post.tsv")
    run([BIN, "probe", os.path.join(burst, "model.cinf"), probes, post_scores], cwd=CWD)
    post, _ = profile_acc(post_scores, itdir, "post")

    rows = fam_table(pre, post)
    print("\nper-family movement (probe acc, same fresh probes):")
    regressed = []
    tot_pre = tot_post = 0.0
    for fam, a, b in rows:
        print("  %-10s %s -> %s" % (fam,
              "%.3f" % a if a is not None else "  -  ",
              "%.3f" % b if b is not None else "  -  "))
        if a is not None and b is not None:
            tot_pre += a; tot_post += b
            if b < a - 0.10 or (a >= 0.50 and b < 0.50):
                regressed.append("%s %.3f->%.3f" % (fam, a, b))
    n = max(1, len([r for r in rows if r[1] is not None and r[2] is not None]))
    overall_drop = (tot_pre - tot_post) / n
    entry = {"iter": idx, "dir": itdir, "head_before": head,
             "steps": args.steps, "lr": args.lr,
             "table": {f: [a, b] for f, a, b in rows}}
    if regressed or overall_drop > 0.05:
        reason = "; ".join(regressed) if regressed else "overall drop %.3f" % overall_drop
        qdir = os.path.join(args.workdir, "quarantine", "iter-%03d-burst" % idx)
        os.makedirs(os.path.dirname(qdir), exist_ok=True)
        shutil.move(burst, qdir)
        st["quarantine"].append({"dir": qdir, "reason": reason, "iter": idx})
        entry["verdict"] = "QUARANTINED: " + reason
        print("VERDICT: QUARANTINED — %s" % reason)
    else:
        st["lineage"].append({"dir": burst, "manifest": manifest_sha(burst),
                               "parent": manifest_sha(head), "note": "ace iter %d" % idx})
        st["lineage_head"] = burst
        entry["verdict"] = "ADVANCED"
        print("VERDICT: lineage ADVANCED to %s" % burst)
    st["iterations"].append(entry)
    save_state(args.workdir, st)
    return 0

def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("init"); p.add_argument("--src", required=True)
    p.add_argument("--workdir", required=True); p.set_defaults(fn=cmd_init)
    p = sub.add_parser("iterate"); p.add_argument("--workdir", required=True)
    p.add_argument("--steps", type=int, default=240); p.add_argument("--lr", default="0.0001")
    p.add_argument("--mix-total", type=int, default=512); p.add_argument("--per-level", type=int, default=6)
    p.add_argument("--teacher", default=""); p.set_defaults(fn=cmd_iterate)
    args = ap.parse_args()
    return args.fn(args)

if __name__ == "__main__":
    sys.exit(main())
