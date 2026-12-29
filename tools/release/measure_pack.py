#!/usr/bin/env python3
"""tools/release/measure_pack.py — Cordon One release measurement pack.

One scripted run that produces a candidate's release numbers, in order:

  1. Identity      — checkpoint manifest hash, model.cinf sha256, step,
                     parameter count, training tokens (from cursor.txt).
  2. Artefact      — FP32 checkpoint -> int8 serving artefact (weights.bcq)
                     via one/release/serve_tool.cor (bc_quant machinery).
  3. Paired check  — the SAME measurements on the FP32 weights and on the
                     FP32 round-trip of the quantised artefact:
                       * strict battery (v1-eval, 4 modes x 50 items)
                       * ACE probe sets (--probe-sets), per-set ok counts
                     Any capability drop is reported per item family —
                     the contract's rule is NO regression after
                     compression, and this pack is where it is proven
                     or refuted.
  4. Serving       — artefact bytes; serving RAM = peak RSS of the
                     servegen load path (bcq vs f32), via /usr/bin/time.
  5. Atomic summary— if --atomic-results is given, the candidate's
                     micro-gate results (latest attempt per operation /
                     level / probe kind) parsed from the atomic track's
                     result TSVs.
  6. Samples       — verbatim fixed-prompt generations from the FP32
                     checkpoint (v1-sampler) and from the artefact
                     (servegen bcq), filed unedited.

Output (in --out): measurements.json, report.md, scoreboard-row.md.
The scoreboard row follows THE FRACTION PLAN: score - parameters -
training tokens - serving memory - verification status, failures stated.

Heavy steps run under modula-agent-run + nice when available, one at a
time; the pack never touches the live preview or any service.

Usage:
  measure_pack.py --ckpt DIR --name NAME --step N --out DIR \
      [--eval-ws DIR] [--probe-sets f1.txt,f2.txt] \
      [--atomic-results DIR] [--skip-battery]
Defaults: --eval-ws /root/qa-eval-s90163 (build/v1-eval, build/v1-sampler).
"""
import argparse, hashlib, json, os, re, shutil, subprocess, sys, time
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
SERVE_TOOL = REPO / "build" / "serve-tool"
_ace_candidates = [os.environ.get("CORDON_ACE_MODEL", ""), str(REPO / "build" / "ace-model"),
                   "/root/cordon-ace/build/ace-model"]
ACE_MODEL = next((Path(p) for p in _ace_candidates if p and Path(p).exists()), Path(_ace_candidates[1]))


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with open(p, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def run(cmd, cwd=None, env_extra=None, nice=True):
    """Run one command, sequentially; wrap in modula-agent-run+nice if present."""
    full = [str(c) for c in cmd]
    if nice and shutil.which("modula-agent-run"):
        full = ["modula-agent-run", "nice", "-n", "10"] + full
    env = dict(os.environ)
    if env_extra:
        env.update(env_extra)
    t0 = time.time()
    r = subprocess.run(full, cwd=cwd, env=env, capture_output=True, text=True)
    return r, time.time() - t0


def read_cursor(ckpt: Path):
    """House cursor.txt: runid, step, tokens, supervised, targets, wall, cpu, parent."""
    lines = (ckpt / "cursor.txt").read_text().splitlines()
    out = {"raw_lines": lines}
    if len(lines) >= 7:
        try:
            out.update(step=int(lines[1]), tokens=int(lines[2]),
                       supervised=int(lines[3]), targets=int(lines[4]))
        except ValueError:
            pass
    return out


def freeze_rt_workspace(base: Path, rt_model: Path, src_ckpt: Path, step: int) -> Path:
    """Build a house-format checkpoint dir for the round-trip weights so the
    standard verified loader accepts it: fresh manifest over the round-trip
    model.cinf + the candidate's optimiser files/cursor, verified marker =
    sha256(manifest). Labelled round-trip in the report; never a candidate."""
    d = base / "checkpoints" / "v1" / f"s{step}"
    d.mkdir(parents=True, exist_ok=True)
    shutil.copy2(rt_model, d / "model.cinf")
    for f in ("m.cinf", "v.cinf", "cursor.txt"):
        src = src_ckpt / f
        if src.exists():
            shutil.copy2(src, d / f)
    files = [f for f in ("model.cinf", "m.cinf", "v.cinf", "cursor.txt") if (d / f).exists()]
    manifest = "".join(f"{sha256_file(d / f)}  {f}\n" for f in files)
    (d / "SHA256SUMS.txt").write_text(manifest)
    (d / "verified").write_text(hashlib.sha256(manifest.encode()).hexdigest() + "\n")
    return d


def battery(eval_ws: Path, ckpt: Path, step: int, out: Path, tag: str):
    """Run v1-eval for one arm in an isolated workspace; return mode scores."""
    ws = out / f"battery-{tag}"
    link = ws / "checkpoints" / "v1" / f"s{step}"
    link.parent.mkdir(parents=True, exist_ok=True)
    if link.exists() or link.is_symlink():
        link.unlink() if link.is_symlink() else shutil.rmtree(link)
    if tag == "f32":
        link.symlink_to(ckpt.resolve())
    else:
        freeze_rt_workspace(ws, ckpt, CURRENT_SRC[0], step)
    r, dt = run([eval_ws / "build" / "v1-eval", step], cwd=ws)
    (out / f"battery-{tag}.stdout.log").write_text(r.stdout)
    (out / f"battery-{tag}.stderr.log").write_text(r.stderr)
    scores = {}
    for line in (r.stdout + "\n" + r.stderr).splitlines():  # SCORE lines are eprint (stderr); ITEM lines are stdout
        m = re.match(r"SCORE (\S+) (\d+)/(\d+)", line)
        if m:
            scores[m.group(1)] = (int(m.group(2)), int(m.group(3)))
    return {"scores": scores, "seconds": round(dt, 1), "rc": r.returncode}


def ace_probe(model_cinf: Path, item_file: Path, out_tsv: Path):
    r, dt = run([ACE_MODEL, "probe", model_cinf, item_file, out_tsv])
    if r.returncode != 0:
        return {"error": (r.stdout + r.stderr)[-400:], "seconds": round(dt, 1)}
    ok = tot = 0
    per = {}
    for line in out_tsv.read_text().splitlines():
        parts = line.split("\t")
        if len(parts) < 4:
            continue
        tot += 1
        good = parts[3] == "1"
        ok += good
        per[parts[2]] = per.get(parts[2], [0, 0])
        per[parts[2]][1] += 1
        per[parts[2]][0] += good
    return {"ok": ok, "total": tot, "per_structure": per, "seconds": round(dt, 1)}


def peak_rss_kb(time_log: Path):
    m = re.search(r"Maximum resident set size \(kbytes\): (\d+)", time_log.read_text())
    return int(m.group(1)) if m else None


def servegen(mode: str, dir_: Path, out: Path, tag: str):
    log = out / f"servegen-{tag}.time"
    cmd = ["/usr/bin/time", "-v", str(SERVE_TOOL), "servegen", mode, str(dir_)]
    full = ["modula-agent-run", "nice", "-n", "10"] + cmd if shutil.which("modula-agent-run") else cmd
    r = subprocess.run(full, capture_output=True, text=True)
    (out / f"samples-{tag}.txt").write_text(r.stdout)
    log.write_text(r.stderr)
    return {"rss_kb": peak_rss_kb(log), "rc": r.returncode}


def atomic_summary(results_dir: Path):
    """Latest result per (operation, level, probe-kind) from atomic TSVs."""
    rows = {}
    for tsv in sorted(results_dir.glob("*.tsv")):
        m = re.match(r"(.+?)-(fit|gen|phrasing|codefit|codefull31|codevar)\.tsv$", tsv.name)
        if not m:
            continue
        ok = tot = 0
        for line in tsv.read_text().splitlines():
            parts = line.split("\t")
            if len(parts) < 4:
                continue
            tot += 1
            ok += parts[3] == "1"
        rows[tsv.name] = f"{ok}/{tot}"
    base = results_dir / "baseline.json"
    return {"files": rows, "baseline": json.loads(base.read_text()) if base.exists() else None}


CURRENT_SRC = [None]  # candidate ckpt, for freeze_rt_workspace


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ckpt", required=True)
    ap.add_argument("--name", required=True)
    ap.add_argument("--step", required=True, type=int)
    ap.add_argument("--out", required=True)
    ap.add_argument("--eval-ws", default="/root/qa-eval-s90163")
    ap.add_argument("--probe-sets", default="")
    ap.add_argument("--atomic-results", default="")
    ap.add_argument("--skip-battery", action="store_true")
    a = ap.parse_args()

    ckpt, out, eval_ws = Path(a.ckpt), Path(a.out), Path(a.eval_ws)
    CURRENT_SRC[0] = ckpt
    out.mkdir(parents=True, exist_ok=True)
    M = {"candidate": a.name, "step": a.step, "generated": time.strftime("%Y-%m-%d %H:%M GMT", time.gmtime())}

    # 1. Identity
    M["model_sha256"] = sha256_file(ckpt / "model.cinf")
    M["manifest_sha256"] = sha256_file(ckpt / "SHA256SUMS.txt")
    M["fp32_bytes"] = (ckpt / "model.cinf").stat().st_size
    M["cursor"] = read_cursor(ckpt)

    # 2. Artefact
    art_dir = out / "artefact"
    r, _ = run([SERVE_TOOL, "quantise", ckpt, art_dir, a.step])
    (out / "quantise.log").write_text(r.stdout + r.stderr)
    if r.returncode != 0:
        M["quantise_error"] = (r.stdout + r.stderr)[-500:]
        finish(M, out, a)
        return
    q = re.search(r"params=(\d+)", r.stdout)
    M["params"] = int(q.group(1)) if q else None
    M["bcq_bytes"] = (art_dir / "weights.bcq").stat().st_size
    M["bcq_sha256"] = sha256_file(art_dir / "weights.bcq")
    M["compression_ratio"] = round(M["bcq_bytes"] / M["fp32_bytes"], 4)

    # Round-trip for paired probes
    rt_dir = out / "roundtrip"
    r, _ = run([SERVE_TOOL, "dequantise", art_dir, rt_dir])
    (out / "dequantise.log").write_text(r.stdout + r.stderr)
    rt_model = rt_dir / "model.cinf"

    # 3a. Paired strict battery
    if not a.skip_battery:
        M["battery_f32"] = battery(eval_ws, ckpt, a.step, out, "f32")
        M["battery_rt"] = battery(eval_ws, rt_model, a.step, out, "rt")

    # 3b. Paired ACE probes
    if a.probe_sets:
        M["probes"] = {}
        for f in a.probe_sets.split(","):
            f = f.strip()
            if not f:
                continue
            name = Path(f).stem
            M["probes"][name] = {
                "f32": ace_probe(ckpt / "model.cinf", Path(f), out / f"probe-{name}-f32.tsv"),
                "rt": ace_probe(rt_model, Path(f), out / f"probe-{name}-rt.tsv"),
            }

    # 4. Serving RAM + artefact samples
    M["servegen_f32"] = servegen("f32", ckpt, out, "f32")
    M["servegen_bcq"] = servegen("bcq", art_dir, out, "bcq")

    # 5. Atomic summary
    if a.atomic_results:
        M["atomic"] = atomic_summary(Path(a.atomic_results))

    finish(M, out, a)


def finish(M, out: Path, a):
    (out / "measurements.json").write_text(json.dumps(M, indent=1, default=str))
    # Scoreboard row
    b = M.get("battery_f32", {}).get("scores", {})
    def sc(k):
        return f"{b[k][0]}/{b[k][1]}" if k in b else "PENDING"
    tokens = M.get("cursor", {}).get("tokens", "PENDING")
    rss = M.get("servegen_bcq", {}).get("rss_kb")
    row = (f"| {M['candidate']} (step {M['step']}) | neural {sc('neural')} - think {sc('neural-think')} "
           f"- tool-assisted {sc('workspace')} | {M.get('params', 'PENDING')} | {tokens} | "
           f"artefact {M.get('bcq_bytes', 'PENDING')} B int8, serving RSS "
           f"{round(rss / 1024, 1) if rss else 'PENDING'} MiB | measured by release pack "
           f"{M['generated']}; manifest {M.get('manifest_sha256', '')[:12]} |")
    (out / "scoreboard-row.md").write_text(row + "\n")
    # Report
    L = [f"# Release measurement pack — {M['candidate']} (step {M['step']})", "",
         f"Generated {M['generated']} by tools/release/measure_pack.py.", "",
         f"- model.cinf sha256 `{M['model_sha256']}`",
         f"- checkpoint manifest sha256 `{M['manifest_sha256']}`",
         f"- parameters: {M.get('params', 'PENDING')}",
         f"- training tokens (cursor): {tokens}",
         f"- FP32 weights: {M['fp32_bytes']} B -> int8 artefact: {M.get('bcq_bytes', 'FAILED')} B "
         f"(ratio {M.get('compression_ratio', '-')})",
         f"- serving RSS: f32 {M.get('servegen_f32', {}).get('rss_kb')} KB, "
         f"bcq {M.get('servegen_bcq', {}).get('rss_kb')} KB (servegen load path, /usr/bin/time -v)", ""]
    if "battery_f32" in M:
        L += ["## Strict battery (paired)", "",
              "| mode | FP32 | int8 round-trip | delta |", "|---|---|---|---|"]
        rt = M["battery_rt"]["scores"]
        for k, (n, d) in M["battery_f32"]["scores"].items():
            rn = rt.get(k, (None, d))[0]
            L.append(f"| {k} | {n}/{d} | {rn}/{d} | {'-' if rn is None else rn - n:+d} |")
        L.append("")
    if "probes" in M:
        L += ["## ACE probes (paired)", "", "| set | FP32 | int8 round-trip | delta |", "|---|---|---|---|"]
        for name, p in M["probes"].items():
            f, r = p["f32"], p["rt"]
            if "ok" in f and "ok" in r:
                L.append(f"| {name} | {f['ok']}/{f['total']} | {r['ok']}/{r['total']} | {r['ok'] - f['ok']:+d} |")
            else:
                L.append(f"| {name} | ERROR | ERROR | - |")
        L.append("")
    if "atomic" in M:
        L += ["## Atomic micro-gate summary", ""]
        for k, v in M["atomic"]["files"].items():
            L.append(f"- {k}: {v}")
        L.append("")
    L += ["## Scoreboard row", "", "```", row, "```", "",
          "Samples: samples-f32.txt (checkpoint) and samples-bcq.txt (artefact), verbatim."]
    (out / "report.md").write_text("\n".join(L) + "\n")
    print(row)
    print(f"pack written to {out}")


if __name__ == "__main__":
    main()
