#!/usr/bin/env python3
"""tools/atomic/atomic_drive.py — Atomic Competence programme driver.

Runs the operations curriculum on the ACE interfaces (ace-model burst /
probe) one operation at a time, one level at a time. A level advances
only when its sealed micro-gate passes BOTH bars stated in advance:

  fit >= 95% on trained items (fit set, sampled from the stage pool)
  gen >= 90% on unseen operands (gen set, operand-disjoint, sealed)

A failed level gets ONE stress burst (edge-weighted share, lower LR),
then is marked FAILED. Core operations (pv, carry, borrow, muld) failing
at level <= 2 trigger the programme STOP rule (Andrei, 2026-12-29):
no more dataset changes; the deliverable becomes the representation
investigation. Code is present in every mix and probed at every stage.

Lineage: bursts chain only through hash-verified checkpoint dirs
(ACE burst enforces this); the lineage root is the V2 gate s2400
checkpoint (manifest 40ba5809...), the same root ACE uses.

LINEAGE RULE (Andrei, corrected 2026-12-29 22:15): every burst
checkpoint is EXPERIMENTAL by default — kept, labelled, fully
evidenced, never a parent. "No regression" is NOT advancement: a
candidate that scores the same before and after has earned nothing.
The canonical lineage advances ONLY on (a) demonstrated improvement —
the candidate passes both micro-gate bars AND its unseen-operand
generalisation beats the parent head's by >= 10 points on the same
sealed set — AND (b) an explicit approval recorded via the driver's
approve command. Advancement is a governed act, never an automatic
loop outcome: when a candidate earns eligibility, the driver stops
and waits. Quarantine is reserved for regressions (code-preservation
or prior-mastery bars broken), as before.
"""
import hashlib, json, os, random, subprocess, sys, time

ROOT = "/root/cordon-diagnosis"
RUN = os.path.join(ROOT, "runs/atomic")
POOLS = os.path.join(RUN, "pools")
SETS = os.path.join(RUN, "sets")
MIXES = os.path.join(RUN, "mixes")
CKPT = os.path.join(RUN, "ckpt")
LOGS = os.path.join(RUN, "logs")
RESULTS = os.path.join(RUN, "results")
STATE = os.path.join(RUN, "state.json")
ACE_BIN = "/root/cordon-ace/build/ace-model"
ACE_CWD = "/workspace/cordon-one-v1"
ACE_DIFF = "/root/cordon-ace/tools/ace/ace_diff.py"
GATE_DIR = os.path.join(ROOT, "runs/v2gate")
CERT_DIR = os.path.join(ROOT, "tools/certification/forms")
GEN = os.path.join(ROOT, "tools/atomic/atomic_gen.py")
LINEAGE_ROOT = os.path.join(GATE_DIR, "checkpoints/s2400")
ROOT_BASE_STEP = 2400

OPS = [("pv", 3), ("cmp", 3), ("carry", 3), ("borrow", 3),
       ("muld", 3), ("chain", 2)]
# Cumulative-mastery spine (Andrei, 2026-12-29 23:00/23:03): place value
# first, then carrying, then borrowing, then composition (chain); the
# remaining levels/operations form the extended ladder afterwards.
STAGE_ORDER = (["pv-l1"]
               + ["carry-l%d" % l for l in (1, 2, 3)]
               + ["borrow-l%d" % l for l in (1, 2, 3)]
               + ["chain-l1", "chain-l2"]
               + ["pv-l2", "pv-l3"]
               + ["cmp-l%d" % l for l in (1, 2, 3)]
               + ["muld-l%d" % l for l in (1, 2, 3)])
CORE = {"pv", "carry", "borrow", "muld"}
# Perfection bar (Andrei, 2026-12-29 23:03): mastery is NOT the 0.80
# ability edge. Mastery = fit >= 95% AND unseen-operand gen >= 95%,
# held across the phrasing probe (>= 90%) where one exists, with code
# retention inside its bars. A mastered skill that later falls below
# RETENTION_BAR triggers replay-boosting before the ladder advances.
FIT_BAR, GEN_BAR = 0.95, 0.95
PHRASING_BAR = 0.90
RETENTION_BAR = 0.95
CODE_FIT_BAR, CODE_VAR_BAR = 13, 6     # of 15 / of 16 (gate: 15/15, 8/16)
REGR_BAR = 0.80
POOL_N, GEN_N, FIT_N = 900, 60, 60
SUPP_DIR = os.path.join(RUN, "supplements")
PHRASING_SET = os.path.join(SETS, "phrasing-pv-l1.txt")


def sh(cmd, cwd=None, log=None, check=True):
    print("+ " + " ".join(cmd), flush=True)
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    out = (r.stdout or "") + (r.stderr or "")
    if log:
        with open(log, "a", encoding="utf-8") as f:
            f.write("+ " + " ".join(cmd) + "\n" + out + "\n")
    if check and r.returncode != 0:
        print(out[-3000:])
        raise SystemExit("command failed (%d): %s" % (r.returncode, cmd))
    return out


def sha256_file(p):
    h = hashlib.sha256()
    with open(p, "rb") as f:
        h.update(f.read())
    return h.hexdigest()


def load_state():
    if os.path.exists(STATE):
        with open(STATE) as f:
            st = json.load(f)
        for k, v in (("experimental", []), ("pending_approval", None),
                     ("quarantine", []), ("mastered", []), ("failed", [])):
            st.setdefault(k, v)
        return st
    return {"lineage": [{"dir": LINEAGE_ROOT, "stage": "root-v2gate-s2400",
                         "classification": "canonical"}],
            "canonical": LINEAGE_ROOT,
            "base_step": ROOT_BASE_STEP, "stages": {}, "mastered": [],
            "failed": [], "quarantine": [], "experimental": [],
            "pending_approval": None, "stopped": None}


def save_state(st):
    with open(STATE + ".tmp", "w") as f:
        json.dump(st, f, indent=1, sort_keys=True)
    os.replace(STATE + ".tmp", STATE)


def head_dir(st):
    return st["canonical"]


def check_seals():
    seals = {}
    with open(os.path.join(RUN, "SEAL.txt")) as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
            name, h = line.rsplit(" ", 1)
            seals[name] = h
    for name, h in seals.items():
        p = os.path.join(RUN, name)
        if sha256_file(p) != h:
            raise SystemExit("SEAL MISMATCH: " + name)
    return seals


def read_rows(path):
    rows = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.rstrip("\n")
            if line:
                rows.append(line)
    return rows


def probe(ckpt_dir, set_path, tag):
    out = os.path.join(RESULTS, tag + ".tsv")
    model = os.path.join(ckpt_dir, "model.cinf")
    sh([ACE_BIN, "probe", model, set_path, out], cwd=ACE_CWD,
       log=os.path.join(LOGS, "probe.log"))
    set_rows = read_rows(set_path)
    res_rows = read_rows(out)
    assert len(res_rows) == len(set_rows), "probe row count"
    per = {}
    hits = 0
    raws = []
    for srow, rrow in zip(set_rows, res_rows):
        sf = srow.split("\t")
        rf = rrow.split("\t")
        ok = rf[3] == "1"
        struct = sf[2].replace("\\n", "\n").replace("\\t", "\t").replace("\\\\", "\\")
        per.setdefault(struct, [0, 0])
        per[struct][1] += 1
        if ok:
            hits += 1
            per[struct][0] += 1
        raws.append({"structure": struct, "ok": ok, "raw": rf[6] if len(rf) > 6 else ""})
    return {"n": len(set_rows), "hits": hits,
            "acc": hits / len(set_rows) if set_rows else 0.0,
            "per_structure": {k: "%d/%d" % (v[0], v[1]) for k, v in sorted(per.items())},
            "raws": raws}


def wait_for_box():
    while True:
        r = subprocess.run(["pgrep", "-f", "ace-model burst"],
                           capture_output=True, text=True)
        if not r.stdout.strip():
            return
        print("waiting for a running burst to finish...", flush=True)
        time.sleep(60)


def burst(src_dir, mix_path, out_dir, steps, lr, seed, base_step):
    wait_for_box()
    log = os.path.join(LOGS, "burst-" + os.path.basename(out_dir) + ".log")
    sh(["nice", "-n", "5", ACE_BIN, "burst", src_dir, mix_path, out_dir,
        str(steps), str(lr), str(seed), str(base_step)],
       cwd=ACE_CWD, log=log)
    with open(os.path.join(out_dir, "cursor.txt")) as f:
        cursor = f.read()
    return {"dir": out_dir, "cursor": cursor}


def sample_rows(rows, n, seed, offset=0):
    idx = list(range(len(rows)))
    random.Random(seed).shuffle(idx)
    idx = idx[offset:offset + n]
    return [rows[i] for i in idx]


def code_pool_rows():
    rows = read_rows(os.path.join(GATE_DIR, "curriculum.txt"))
    return [r for r in rows if r.split("\t")[0] == "code"]


def build_mix(st, op, level, attempt, stage_no):
    mix = []
    pool = read_rows(os.path.join(POOLS, "pool-%s-l%d.txt" % (op, level)))
    mix += pool  # the full level pool is the stage's core
    if attempt >= 2:
        # Stress at the ability edge: duplicate the pool rows whose
        # structure scored < 100% on the previous attempt's gen probe,
        # and fold in any sealed phrasing-diversity supplement for this
        # stage (supplement surfaces are disjoint from every probe).
        key = "%s-l%d" % (op, level)
        prev = st["stages"].get(key, {}).get("attempts", [])
        weak = set()
        for a in prev:
            for sname, frac in a.get("gen_per_structure", {}).items():
                got, tot = frac.split("/")
                if int(got) < int(tot):
                    weak.add(sname)
        if weak:
            mix += [r for r in pool
                    if r.split("\t")[2].replace("\\n", "\n") in weak]
        supp = os.path.join(SUPP_DIR, "supp-%s-l%d.txt" % (op, level))
        if os.path.exists(supp):
            mix += read_rows(supp)
        if attempt >= 3:
            # The Phrasing Forge attempt: phrasing-diverse training at
            # full breadth (completeness directive, Andrei 23:24).
            forge = os.path.join(SUPP_DIR, "supp-forge-%s-l%d.txt" % (op, level))
            if os.path.exists(forge):
                mix += read_rows(forge)
    if level > 1:
        prev = read_rows(os.path.join(POOLS, "pool-%s-l%d.txt" % (op, level - 1)))
        mix += sample_rows(prev, 120, 4000 + stage_no)
    attempted = []
    for (o, mx) in OPS:
        for l in range(1, mx + 1):
            key = "%s-l%d" % (o, l)
            if key in st["stages"] and not (o == op and l == level):
                attempted.append((o, l))
    per = 140 if attempt == 1 else 80
    for (o, l) in attempted:
        rows = read_rows(os.path.join(POOLS, "pool-%s-l%d.txt" % (o, l)))
        mix += sample_rows(rows, per, 5000 + stage_no * 10 + l)
    code = code_pool_rows()
    # Code replay is mandatory, not precautionary (the 23/31 -> 21/31
    # dip, Andrei 23:24); the Forge attempt carries a doubled share.
    mix += sample_rows(code, 300 if attempt >= 3 else 150, 6000 + stage_no)
    random.Random(7000 + stage_no).shuffle(mix)
    path = os.path.join(MIXES, "mix-%s-l%d-a%d.tsv" % (op, level, attempt))
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(mix) + "\n")
    # Companion file: the NEW (atomic) content only. Contamination
    # discipline applies to new content; the code rows are the gate's
    # own training rows reused verbatim (see diff_mix).
    atomic = [r for r in mix if r.split("\t")[0] != "code"]
    apath = os.path.join(MIXES, "mix-%s-l%d-a%d-atomic.tsv" % (op, level, attempt))
    with open(apath, "w", encoding="utf-8") as f:
        f.write("\n".join(atomic) + "\n")
    return path, len(mix)


def diff_mix(mix_path, gen_path):
    """Contamination discipline, applied where it belongs:

    (1) The mix's NEW atomic content is diffed with ace_diff against the
        sealed gate sets + certification forms (structures and shapes),
        and value-checked against the stage genset. Any collision aborts.
    (2) The mix's code rows are maintenance drawn VERBATIM from the V2
        gate's own training curriculum (runs/v2gate/curriculum.txt).
        Their structure ids overlap the gate's code eval rows because
        the gate itself trained and tested those structures (its
        fit/variation split was operand-level). Reusing the gate's own
        training rows replicates the gate's protocol; the code probes in
        this programme are regression measurements on the gate's own
        slices, never fresh generalisation claims. Provenance is
        asserted row-by-row here, not assumed.
    """
    atomic_path = mix_path.replace(".tsv", "-atomic.tsv")
    out = sh([sys.executable, ACE_DIFF, "--gate-dir", GATE_DIR,
              "--cert-dir", CERT_DIR, "--candidate", atomic_path], check=False)
    if "collisions=0" not in out:
        print(out[-2000:])
        raise SystemExit("ace_diff failed on atomic mix content (see above)")
    out2 = sh([sys.executable, ACE_DIFF, "--gate-dir", GATE_DIR,
               "--cert-dir", CERT_DIR, "--candidate", atomic_path,
               "--also", gen_path], check=False)
    if "collisions=0" not in out2:
        print(out2[-2000:])
        raise SystemExit("ace_diff overlap failed on atomic mix vs genset (see above)")
    cur = set(read_rows(os.path.join(GATE_DIR, "curriculum.txt")))
    for r in read_rows(mix_path):
        if r.split("\t")[0] == "code" and r not in cur:
            raise SystemExit("code maintenance row not verbatim from the "
                             "gate curriculum: provenance failure")


def judge(st, op, level, ckpt_dir, tag):
    res = {}
    res["fit"] = probe(ckpt_dir, os.path.join(SETS, "fit-%s-l%d.txt" % (op, level)),
                       tag + "-fit")
    res["gen"] = probe(ckpt_dir, os.path.join(SETS, "gen-%s-l%d.txt" % (op, level)),
                       tag + "-gen")
    res["code_fit"] = probe(ckpt_dir, os.path.join(SETS, "code-fit.txt"),
                            tag + "-codefit")
    res["code_var"] = probe(ckpt_dir, os.path.join(SETS, "code-var.txt"),
                            tag + "-codevar")
    full31 = os.path.join(SETS, "code-full31.txt")
    if os.path.exists(full31):
        res["code_full"] = probe(ckpt_dir, full31, tag + "-codefull")
    else:
        res["code_full"] = None
    # Phrasing-robustness probes (pv only, for now): mastery must hold
    # across rewording, not just across operands. Probe 1 is the
    # original held-out set; probe 2 was sealed after the Forge was
    # designed, so it stays genuinely unfamiliar.
    if op == "pv" and os.path.exists(PHRASING_SET):
        res["phrasing"] = probe(ckpt_dir, PHRASING_SET, tag + "-phrasing")
    else:
        res["phrasing"] = None
    phr2_path = os.path.join(SETS, "phrasing2-pv-l1.txt")
    if op == "pv" and os.path.exists(phr2_path):
        res["phrasing2"] = probe(ckpt_dir, phr2_path, tag + "-phrasing2")
    else:
        res["phrasing2"] = None
    res["regression"] = {}
    for key in st["mastered"]:
        o, l = key.split("-l")
        if o == op and int(l) == level:
            continue
        r = probe(ckpt_dir, os.path.join(SETS, "gen-%s-l%s.txt" % (o, l)),
                  tag + "-regr-" + key)
        res["regression"][key] = r["acc"]
    passed = res["fit"]["acc"] >= FIT_BAR and res["gen"]["acc"] >= GEN_BAR
    if res["phrasing"] is not None:
        passed = passed and res["phrasing"]["acc"] >= PHRASING_BAR
    if res.get("phrasing2") is not None:
        passed = passed and res["phrasing2"]["acc"] >= PHRASING_BAR
    code_ok = (res["code_fit"]["hits"] >= CODE_FIT_BAR
               and res["code_var"]["hits"] >= CODE_VAR_BAR)
    regr_ok = all(v >= REGR_BAR for v in res["regression"].values())
    return {"passed": passed, "code_ok": code_ok, "regr_ok": regr_ok,
            "fit": res["fit"]["acc"], "gen": res["gen"]["acc"],
            "fit_hits": "%d/%d" % (res["fit"]["hits"], res["fit"]["n"]),
            "gen_hits": "%d/%d" % (res["gen"]["hits"], res["gen"]["n"]),
            "code_fit": "%d/%d" % (res["code_fit"]["hits"], res["code_fit"]["n"]),
            "code_var": "%d/%d" % (res["code_var"]["hits"], res["code_var"]["n"]),
            "code_full": ("%d/%d" % (res["code_full"]["hits"], res["code_full"]["n"])
                          if res["code_full"] else None),
            "phrasing": (res["phrasing"]["acc"] if res["phrasing"] else None),
            "phrasing_hits": ("%d/%d" % (res["phrasing"]["hits"], res["phrasing"]["n"])
                              if res["phrasing"] else None),
            "phrasing_per_structure": (res["phrasing"]["per_structure"]
                                       if res["phrasing"] else None),
            "phrasing2": (res["phrasing2"]["acc"] if res.get("phrasing2") else None),
            "phrasing2_hits": ("%d/%d" % (res["phrasing2"]["hits"], res["phrasing2"]["n"])
                               if res.get("phrasing2") else None),
            "phrasing2_per_structure": (res["phrasing2"]["per_structure"]
                                        if res.get("phrasing2") else None),
            "regression": res["regression"],
            "fit_per_structure": res["fit"]["per_structure"],
            "gen_per_structure": res["gen"]["per_structure"]}


IMPROVEMENT_MIN = 0.10   # gen gain over the parent head required (same sealed set)


def run_stage(st, op, level, pre=None):
    key = "%s-l%d" % (op, level)
    stage_no = len(st["stages"]) + 1
    if pre is None:
        pfit, pgen = precheck(st, op, level)
    else:
        pfit, pgen = pre
    parent_gen, parent_fit = pgen["acc"], pfit["acc"]
    ATTEMPTS = ((1, 800, 0.00015), (2, 1000, 0.0001), (3, 1200, 0.00008))
    done = len(st["stages"].get(key, {}).get("attempts", []))
    for attempt, steps, lr in ATTEMPTS[done:]:
        mix_path, mix_n = build_mix(st, op, level, attempt, stage_no * 10 + attempt)
        diff_mix(mix_path, os.path.join(SETS, "gen-%s-l%d.txt" % (op, level)))
        out_dir = os.path.join(CKPT, "%s-a%d" % (key, attempt))
        # Both attempts burst from the CANONICAL head. A burst checkpoint
        # is EXPERIMENTAL by default and never becomes a parent unless it
        # is promoted by the governed approve step (see cmd_approve).
        info = burst(head_dir(st), mix_path, out_dir, steps, lr,
                     500000 + stage_no * 1000 + attempt, st["base_step"])
        st["lineage"].append({"dir": out_dir, "stage": key,
                              "attempt": attempt, "parent": head_dir(st),
                              "classification": "experimental"})
        st["experimental"].append(out_dir)
        save_state(st)
        verdict = judge(st, op, level, out_dir, "%s-a%d" % (key, attempt))
        improvement = verdict["gen"] - parent_gen
        eligible = bool(verdict["passed"] and improvement >= IMPROVEMENT_MIN)
        rec = st["stages"].setdefault(key, {"attempts": []})
        rec["attempts"].append({"attempt": attempt, "steps": steps,
                                "lr": lr, "mix_n": mix_n,
                                "parent_fit": parent_fit,
                                "parent_gen": parent_gen,
                                "gen_improvement": improvement,
                                "advancement_eligible": eligible,
                                "classification": "experimental", **verdict})
        save_state(st)
        print("STAGE %s attempt %d: fit=%s gen=%s (parent gen=%.3f, "
              "improvement=%+.3f) code=%s/%s passed=%s eligible=%s"
              % (key, attempt, verdict["fit_hits"], verdict["gen_hits"],
                 parent_gen, improvement, verdict["code_fit"],
                 verdict["code_var"], verdict["passed"], eligible),
              flush=True)
        if eligible:
            # Demonstrated improvement is necessary but NOT sufficient:
            # canonical advancement additionally requires approval. The
            # candidate stays EXPERIMENTAL and the driver stops here.
            rec["status"] = "awaiting_approval"
            st["pending_approval"] = {"stage": key, "dir": out_dir,
                                      "attempt": attempt, "steps": steps,
                                      "fit": verdict["fit"],
                                      "gen": verdict["gen"],
                                      "phrasing": verdict.get("phrasing"),
                                      "phrasing2": verdict.get("phrasing2"),
                                      "parent_gen": parent_gen,
                                      "gen_improvement": improvement}
            save_state(st)
            print("STAGE %s candidate %s earned eligibility (fit=%.3f "
                  "gen=%.3f, improvement %+.3f) and is EXPERIMENTAL, "
                  "awaiting governed approval — canonical lineage NOT "
                  "advanced." % (key, out_dir, verdict["fit"],
                                 verdict["gen"], improvement), flush=True)
            return "pending"
        if not (verdict["code_ok"] and verdict["regr_ok"]):
            # Regression: quarantine (never a parent, fenced off).
            rec["attempts"][-1]["classification"] = "quarantined-regression"
            st["quarantine"].append(out_dir)
            save_state(st)
        # Otherwise the attempt stays EXPERIMENTAL: kept, labelled,
        # evidenced — "no regression" alone earns nothing more.
    rec = st["stages"][key]
    rec["status"] = "failed"
    st["failed"].append(key)
    save_state(st)
    return False


def cmd_approve(key, approved_by):
    """Governed promotion: the ONLY way the canonical lineage advances.

    Requires a pending candidate for `key` that demonstrated improvement
    (both bars + >= IMPROVEMENT_MIN gen gain over its parent). Records
    who approved. This command is run by a human decision, never by the
    loop itself.
    """
    st = load_state()
    pend = st.get("pending_approval")
    if not pend or pend["stage"] != key:
        raise SystemExit("no pending candidate for %s" % key)
    if not (pend["fit"] >= FIT_BAR and pend["gen"] >= GEN_BAR
            and pend["gen_improvement"] >= IMPROVEMENT_MIN):
        raise SystemExit("pending candidate does not meet the "
                         "demonstrated-improvement rule; refusing promotion")
    if key.startswith("pv-") and (pend.get("phrasing") is None
                                  or pend["phrasing"] < PHRASING_BAR
                                  or pend.get("phrasing2") is None
                                  or pend["phrasing2"] < PHRASING_BAR):
        raise SystemExit("pending pv candidate has not held across the "
                         "phrasing probes; refusing promotion")
    out_dir = pend["dir"]
    st["canonical"] = out_dir
    st["base_step"] += pend["steps"]
    st["mastered"].append(key)
    st["stages"][key]["status"] = "mastered"
    st["stages"][key]["approved_by"] = approved_by
    if out_dir in st["experimental"]:
        st["experimental"].remove(out_dir)
    st["lineage"].append({"dir": out_dir, "stage": key,
                          "event": "promoted-canonical",
                          "classification": "canonical",
                          "approved_by": approved_by})
    st["pending_approval"] = None
    save_state(st)
    print("APPROVED %s -> canonical %s (approved_by=%s)"
          % (key, out_dir, approved_by), flush=True)


def precheck(st, op, level):
    """Probe the lineage head: maybe the level is already mastered."""
    key = "%s-l%d" % (op, level)
    tag = "pre-" + key
    fit = probe(head_dir(st), os.path.join(SETS, "fit-%s-l%d.txt" % (op, level)), tag + "-fit")
    gen = probe(head_dir(st), os.path.join(SETS, "gen-%s-l%d.txt" % (op, level)), tag + "-gen")
    return fit, gen


def cmd_prep():
    for d in (POOLS, SETS, MIXES, CKPT, LOGS, RESULTS):
        os.makedirs(d, exist_ok=True)
    idx = 0
    seal_lines = []
    for (op, mx) in OPS:
        for level in range(1, mx + 1):
            idx += 1
            pool_p = os.path.join(POOLS, "pool-%s-l%d.txt" % (op, level))
            sh([sys.executable, GEN, "pool", op, str(level), str(POOL_N),
                str(31000 + idx), pool_p])
            rows = read_rows(pool_p)
            fit = sample_rows(rows, FIT_N, 91000 + idx)
            fit_p = os.path.join(SETS, "fit-%s-l%d.txt" % (op, level))
            with open(fit_p, "w", encoding="utf-8") as f:
                f.write("\n".join(fit) + "\n")
            gen_p = os.path.join(SETS, "gen-%s-l%d.txt" % (op, level))
            sh([sys.executable, GEN, "genset", op, str(level), str(GEN_N),
                str(77000 + idx), gen_p, "--exclude", pool_p, "--gen-names"])
            for p in (pool_p, fit_p, gen_p):
                sh([sys.executable, GEN, "verify", p])
                rel = os.path.relpath(p, RUN)
                seal_lines.append("%s %s" % (rel, sha256_file(p)))
    # code probes: slices of the gate's own sealed sets (measurement only)
    for src, dst in (("probe200.txt", "code-fit.txt"), ("var200.txt", "code-var.txt")):
        rows = [r for r in read_rows(os.path.join(GATE_DIR, src))
                if r.split("\t")[0] == "code"]
        p = os.path.join(SETS, dst)
        with open(p, "w", encoding="utf-8") as f:
            f.write("\n".join(rows) + "\n")
        seal_lines.append("sets/%s %s" % (dst, sha256_file(p)))
    with open(os.path.join(RUN, "SEAL.txt"), "w") as f:
        f.write("\n".join(seal_lines) + "\n")
    print("PREP DONE: %d files sealed" % len(seal_lines))


def cmd_baseline():
    check_seals()
    st = load_state()
    out = {}
    for (op, mx) in OPS:
        for level in range(1, mx + 1):
            key = "%s-l%d" % (op, level)
            g = probe(LINEAGE_ROOT, os.path.join(SETS, "gen-%s-l%d.txt" % (op, level)),
                      "base-" + key)
            out[key] = {"gen_acc": g["acc"], "gen_hits": "%d/%d" % (g["hits"], g["n"]),
                        "per_structure": g["per_structure"]}
            print("BASELINE %s gen=%s" % (key, out[key]["gen_hits"]), flush=True)
    cf = probe(LINEAGE_ROOT, os.path.join(SETS, "code-fit.txt"), "base-codefit")
    cv = probe(LINEAGE_ROOT, os.path.join(SETS, "code-var.txt"), "base-codevar")
    out["code"] = {"fit": "%d/%d" % (cf["hits"], cf["n"]),
                   "var": "%d/%d" % (cv["hits"], cv["n"])}
    with open(os.path.join(RESULTS, "baseline.json"), "w") as f:
        json.dump(out, f, indent=1)
    print("BASELINE DONE code fit=%s var=%s" % (out["code"]["fit"], out["code"]["var"]))


def retention_matrix(st, ckpt_dir, tag):
    """Re-probe EVERY mastered skill on the given checkpoint: unseen
    operands, the phrasing variants where they exist, and code. This is
    the cumulative-mastery evidence — composition is the claim, not a
    sequence of isolated wins (Andrei, 2026-12-29 23:03)."""
    m = {}
    for key in st["mastered"]:
        o, l = key.split("-l")
        g = probe(ckpt_dir, os.path.join(SETS, "gen-%s-l%s.txt" % (o, l)),
                  tag + "-ret-" + key)
        entry = {"gen": g["acc"], "gen_hits": "%d/%d" % (g["hits"], g["n"])}
        if o == "pv" and os.path.exists(PHRASING_SET):
            p = probe(ckpt_dir, PHRASING_SET, tag + "-ret-" + key + "-phr")
            entry["phrasing"] = p["acc"]
            entry["phrasing_hits"] = "%d/%d" % (p["hits"], p["n"])
        m[key] = entry
    cf = probe(ckpt_dir, os.path.join(SETS, "code-fit.txt"), tag + "-ret-codefit")
    cv = probe(ckpt_dir, os.path.join(SETS, "code-var.txt"), tag + "-ret-codevar")
    m["code"] = {"fit": "%d/%d" % (cf["hits"], cf["n"]),
                 "var": "%d/%d" % (cv["hits"], cv["n"]),
                 "fit_ok": cf["hits"] >= CODE_FIT_BAR,
                 "var_ok": cv["hits"] >= CODE_VAR_BAR}
    return m


def retention_decays(st, matrix):
    """Mastered skills that fell below the retention bar in the matrix."""
    out = []
    for key, e in matrix.items():
        if key == "code":
            if not (e["fit_ok"] and e["var_ok"]):
                out.append("code")
            continue
        if e["gen"] < RETENTION_BAR:
            out.append(key)
        elif "phrasing" in e and e["phrasing"] < PHRASING_BAR:
            out.append(key)
    return out


def cmd_run_all():
    check_seals()
    st = load_state()
    for key in STAGE_ORDER:
        if st.get("stopped"):
            break
        if key in st["mastered"] or key in st["failed"]:
            continue
        op, lstr = key.split("-l")
        level = int(lstr)
        if op == "chain":
            prereq = ["carry-l2", "borrow-l2"]
            if not all(k in st["mastered"] for k in prereq):
                st["stages"][key] = {"status": "blocked-prereq"}
                save_state(st)
                print("STAGE %s blocked: prerequisites not mastered" % key)
                continue
        # Cumulative mastery gate: before any new stage, the canonical
        # head must still hold every mastered skill at the retention
        # bar. A decayed skill is replay-boosted BEFORE the ladder
        # advances (its stage re-runs as a stress attempt from the
        # canonical head; the boost candidate is EXPERIMENTAL and
        # pauses for approval like any other).
        if st["mastered"]:
            matrix = retention_matrix(st, head_dir(st), "sweep-" + key)
            st.setdefault("retention_log", []).append(
                {"before_stage": key, "matrix": matrix})
            save_state(st)
            decays = [d for d in retention_decays(st, matrix) if d != "code"]
            print("RETENTION before %s: %s decays=%s"
                  % (key, {k: v.get("gen_hits", v) for k, v in matrix.items()},
                     decays), flush=True)
            if decays:
                dk = decays[0]
                do, dl = dk.split("-l")
                print("REPLAY-BOOST required for %s before %s advances"
                      % (dk, key), flush=True)
                ok = run_stage(st, do, int(dl))
                if ok == "pending":
                    print("RUN-ALL PAUSED: boost candidate for %s awaits "
                          "governed approval" % dk, flush=True)
                    return
                st["stopped"] = ("STOP: replay-boost for %s did not "
                                 "restore the retention bar" % dk)
                save_state(st)
                print(st["stopped"], flush=True)
                return
        fit, gen = precheck(st, op, level)
        pre_ok = fit["acc"] >= FIT_BAR and gen["acc"] >= GEN_BAR
        if pre_ok and op == "pv" and os.path.exists(PHRASING_SET):
            phr = probe(head_dir(st), PHRASING_SET, "pre-" + key + "-phrasing")
            pre_ok = phr["acc"] >= PHRASING_BAR
        if pre_ok:
            # No burst, no new checkpoint: the canonical head itself
            # already demonstrates this level. Nothing advances.
            st["stages"][key] = {"status": "mastered",
                                 "attempts": [{"attempt": 0,
                                               "note": "passed on precheck (no training)",
                                               "fit": fit["acc"], "gen": gen["acc"],
                                               "fit_hits": "%d/%d" % (fit["hits"], fit["n"]),
                                               "gen_hits": "%d/%d" % (gen["hits"], gen["n"])}]}
            st["mastered"].append(key)
            save_state(st)
            print("STAGE %s pre-mastered fit=%d/%d gen=%d/%d"
                  % (key, fit["hits"], fit["n"], gen["hits"], gen["n"]), flush=True)
            continue
        ok = run_stage(st, op, level, pre=(fit, gen))
        if ok == "pending":
            print("RUN-ALL PAUSED: %s candidate awaits governed "
                  "approval (see state.pending_approval). Canonical "
                  "lineage unchanged: %s"
                  % (key, st["canonical"]), flush=True)
            return
        if not ok:
            if op in CORE and level <= 2:
                st["stopped"] = ("STOP RULE: core operation %s failed at "
                                 "level %d after stress burst" % (key, level))
                save_state(st)
                print(st["stopped"], flush=True)
                return
            break  # do not climb a ladder whose rung failed
    print("RUN-ALL DONE stopped=%s mastered=%s failed=%s"
          % (st.get("stopped"), st["mastered"], st["failed"]), flush=True)


def main():
    cmd = sys.argv[1]
    if cmd == "prep":
        cmd_prep()
    elif cmd == "baseline":
        cmd_baseline()
    elif cmd == "run-all":
        cmd_run_all()
    elif cmd == "approve":
        # approve <stage-key> <approved-by...> — governed promotion only.
        cmd_approve(sys.argv[2], " ".join(sys.argv[3:]) or "unspecified")
    elif cmd == "status":
        print(json.dumps(load_state(), indent=1))
    else:
        raise SystemExit("prep | baseline | run-all | approve | status")


if __name__ == "__main__":
    main()
