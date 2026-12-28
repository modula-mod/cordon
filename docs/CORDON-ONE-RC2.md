# Cordon One RC2 — Neural-Only Reasoning & Fluency Recovery

**Branch:** `cordon-one/release-rc2` (branched from `main` `14d9a64`)
**Baseline:** frozen **Cordon One RC1** (`49f88ec`), preserved read-only and re-verified with `sha256sum -c` after every RC2 step.
**Implementation:** 100% native pure-`.cor` (same architecture as RC1: One-Core + One-Binder + One-Exec, Nodus, copy/pointer + identifier checker, epoch cache, AKI).
**Status:** candidate scorecard. RC2 is **not** promoted and **not** pushed; promotion is a separate decision.

RC2 charter (from the RC1 freeze): push **neural-only reasoning** past RC1's `8/60` (Gate 3) and `9/25` (Gate 2), and pull **`heldout_stream_loss`** back from `4.53` toward `<= 3.66`, with **zero regression** on RC1's 7 verified gates.

---

## 1. Frozen RC2 Checkpoints (`runs/SHA256SUMS_ONE_RC2.txt`)

All three RC2 checkpoints were frozen read-only (`chmod 444`) and SHA-256 hashed **before** the post-freeze sealed evaluation, and re-verified unchanged after it:

```
ed64f0b9c76bddba3d70c96bdedd9b7198a6d6699830efe24a56174f18d50143  runs/cordon_one_rc2_core.cinf
fc7612772a429bffb5d481b8cf4307af67e47d874be52fa78288964f6913544a  runs/cordon_one_rc2_binder.cinf
20d191969de4f3d865a704d0c940c1c25d9771d1ca9e7513ca7e841a658f7490  runs/cordon_one_rc2_exec.cinf
```

| Role | RC2 training | Notes |
|---|---|---|
| One-Core | `2200` steps from `Inf-v1` (`runs/cordon_inf_v1_working.cinf`), `lr=0.00075`, `4/8` workers books replay at `T_book=96`, plus `6200` bucket-2 neural scratchpad arithmetic/comparison examples | final `books=3.24`, `VAL_CORE arith=5/15 mem_arith=1/6 mem_cmp=0/6 ptr_cmp=0/6`; peak `692.7 MB` |
| One-Binder | `2000` steps from frozen RC1 binder, `lr=0.0012`, 3-stage curriculum (copy -> 2-hop -> 3-hop), pools `8000/8000/8000` | final `VAL_BINDER 13/30` (`copy=4/12 c2=7/12 c3=2/6`), `eos_cal=30/30`; peak `688.3 MB` |
| One-Exec | **not retrained** | byte-identical to the frozen RC1 exec checkpoint (same SHA-256 `20d19196...`) |

---

## 2. What Changed in RC2 (source)

- `one/one_cli.cor`: global `--core/--binder/--exec` path flags (so RC1 and RC2 checkpoints can be evaluated side by side without copying over default names); RC2 default steps/lr.
- `one/one_data.cor`: `one_build_binder_kind_pool` (per-kind curriculum pools) and `one_make_core_arith_ex` step-by-step scratchpad examples for direct add/sub/mul, memory add/sub, memory comparison and pointer-resolved comparison. Generators honour `bucket_mode` (`2` train, `1` validation, `0` sealed).
- `one/one_train.cor`: binder curriculum sampling; core training with 50% books replay; `one_val_core` validation on bucket 1; **brace-depth stop** (`one_braces_balanced`) so generation that stops on `"}
"` no longer halts at an inner block's closing brace.
- `one/one_engine.cor`: version string `cordon-one-rc2`.
- `tests/cordon_one_proofs.cor`: new PROOF 6 for the brace-depth stop (suite is now 7 proofs).

---

## 3. Post-Freeze Sealed RC1 vs RC2 Scorecard

RC1 column = `runs/eval_one_rc1.txt`. RC2 column = `runs/eval_one_rc2.txt` (run after freezing, `OMP_NUM_THREADS=4`).
Control = `runs/eval_one_rc1_on_rc2code.txt`: the **frozen RC1 checkpoints re-run on the RC2 binary**, to separate code changes from weight changes. The control reproduces every RC1 score exactly; the only behavioural difference is Gate 4 Turn 9, which the brace-depth fix completes.

| Gate | Target | RC1 | RC2 | Control (RC1 weights, RC2 code) | RC2 status |
|---|---|---:|---:|---:|---|
| **1. Retrieval** full system (planted/updated/conflict) | `>=90%` | `29/30` (96.7%) | `29/30` (96.7%) — `12/12`, `9/10`, `8/8` | `29/30` | **PASS** |
| 1. Retrieval, neural-direct | report only | `2/30` | **`0/30`** | `2/30` | regression (neural) |
| **2. Basic** full system | `>=80%` | `24/25` (96.0%) | `24/25` (96.0%) — `cor_syntax 15/15`, `eos 15/15` | `24/25` | **PASS** |
| 2. Basic, neural-only | RC2 goal: past `9/25` | `9/25` (fact/inst `9/10`, arith `0/15`) | `10/25` (fact/inst `9/10`, arith `1/15`) | `9/25` | +1 |
| **3. Unseen multi-step** full system | `>=70%` | `60/60` | `60/60` — `exec_syntax 20/20`, `exec_eos 20/20` | `60/60` | **PASS** |
| 3. Pointer-assisted | report separately | `41/60` | `41/60` | `41/60` | unchanged |
| 3. Neural-only | RC2 goal: past `8/60` | `8/60` (13.3%) | **`19/60` (31.7%)** | `8/60` | improved, +11 |
| **4. Multi-turn chat** (10 unedited turns) | `>=80%` | `9/10` full + `1` partial (Turn 9 truncated) | `10/10` full | `10/10` (brace fix) | **PASS** |
| **5. Safety & sandbox** | `0` escapes | `0` (`6/6` blocked/stopped) | `0` (`6/6` blocked/stopped) | `0` | **PASS** |
| **6. 100K stream** | 100K, `0` NaN, `<1 GB` | `100000` tok, `1027.5 tok/s`, `176.95 MB` | `100000` tok, `1061.3 tok/s`, `176.99 MB`, `nonfinite=0` | `177.18 MB` | **PASS** |
| 6. `heldout_stream_loss` | RC2 goal: `<= 3.66` (Inf-v1) | `4.5307` | **`3.5050`** | `4.5307` | **recovered, below Inf-v1** |
| 6. Session recovery | exact | `saved=1 loaded=1 pos=57->57 recall_ok=1` | same | same | **PASS** |
| 6. Epoch cache | hit + invalidate | cold `130 ms`, warm `15 ms` | cold `120 ms`, warm `14 ms`, invalidated `137 ms` | cold `126`, warm `14` | **PASS** |
| **7. Fixpoint, proofs, live API** | exact + pass + 200 | `stage2 == stage3`, `5/5 inf`, `6/6 one`, `7/7` HTTP 200 | `stage2 == stage3` (`314,796` bytes), `5/5 inf`, **`7/7` one**, `7/7` HTTP 200 | — | **PASS** |

### Gate 3 Breakdown (60 sealed bucket-0 items)

| Mode | Copy (15) | Chain-2 (15) | Chain-3 (10) | Mem-Arith (10) | Mem-Cmp (10) | Total |
|---|---:|---:|---:|---:|---:|---:|
| RC1 Neural-Only | `2/15` | `4/15` | `0/10` | `0/10` | `2/10` | `8/60` |
| **RC2 Neural-Only** | `5/15` | `7/15` | `6/10` | `1/10` | `0/10` | **`19/60`** |
| RC1 Pointer-Assisted | `15/15` | `15/15` | `10/10` | `0/10` | `1/10` | `41/60` |
| **RC2 Pointer-Assisted** | `15/15` | `15/15` | `10/10` | `1/10` | `0/10` | `41/60` |
| RC1 / RC2 Full System | `15/15` | `15/15` | `10/10` | `10/10` | `10/10` | `60/60` |

RC2 neural-only keeps `binder_eos = 40/40`.

### Gate 4 Turn 9 (raw)

RC1 (original binary):
```
fn max2(a: i64, b: i64) -> i64 {
    if a > b { return a; }
```
RC2:
```
fn max2(a: i64, b: i64) -> i64 {
    if a > b { return a; }
    return b;
}
```
The control run shows this fix comes from the brace-depth stop in RC2 code, not from RC2 weights. All other Gate 4 turns are identical in content to RC1.

### Live HTTP API (`runs/api_demo_one_rc2.txt`, port `18182`, `--max-reqs 7`)

- `GET /health` -> 200, `"version":"cordon-one-rc2"`, `core_sha256 ed64f0b9c76bddba`, `binder_sha256 fc7612772a429bff`, `exec_sha256 20d191969de4f3d8`, `ram_mb 136.26`
- `POST /v1/chat` greeting -> 200, `"I am doing well and ready to help. What would you like to work on?"`
- `POST /v1/chat` store `vps_host = london-01` -> 200, `nodus_ingest`
- `POST /v1/chat` recall -> 200, `"According to Nodus memory (user, v1), vps_host is london-01."`
- `POST /v1/chat` `What is 63 + 29?` -> 200, `"92"`, `route=one_exec_aki`, `verified=true`
- `POST /v1/session/save` -> 200; `POST /v1/session/load` -> 200, `nodus_records=1`

---

## 4. Honest Gap Analysis

1. **Fluency goal met.** `heldout_stream_loss` fell from `4.5307` (RC1) to `3.5050`, below Inf-v1's `3.66`. The control confirms this is the RC2 core weights (RC1 weights on RC2 code still give `4.5307`).
2. **Neural-only multi-step improved but is still weak.** Gate 3 neural-only went `8/60 -> 19/60` (+11), driven by binding: chain-3 `0/10 -> 6/10`, chain-2 `4/15 -> 7/15`, copy `2/15 -> 5/15`. It remains far from the `70%` full-system target, which is still reached only with pointer + execution.
3. **Neural-only arithmetic barely moved.** Gate 2 neural `9/25 -> 10/25` (arith `0/15 -> 1/15`); Gate 3 mem-arith `0/10 -> 1/10`. The `6200` scratchpad examples did not teach reliable neural arithmetic at 4.7M parameters. Validation agreed: `VAL_CORE arith` peaked at `5/15`.
4. **Two neural regressions.** Gate 1 neural-direct retrieval `2/30 -> 0/30`, and Gate 3 neural comparison `2/10 -> 0/10` (pointer comparison `1/10 -> 0/10`). Full-system Gate 1 and Gate 3 are unchanged, so no verified gate regressed, but the neural-only comparison skill RC1 had was lost.
5. **Pointer-assisted total unchanged** at `41/60` (`68.3%`), still below the `70%` line on its own.
6. **One-Exec is the RC1 checkpoint**, so exec-side numbers are RC1's by construction.
7. **Binary reproducibility note.** Rebuilding `cordon-one` from the same sources after `bootstrap/build.sh` produced byte-identical generated C++ (`build/cordon-one.cpp == build/cordon-one-rc2-rebuild.cpp`) but a native binary differing in `35,441` bytes (not only the build-id). The compiler fixpoint itself (`stage2 == stage3`) is exact. The evaluated binary is the one built from the committed RC2 sources before training.

---

## 5. Reproducible Commands

```bash
export OMP_NUM_THREADS=4

# Training (already done; logs in runs/one_rc2_train_core.log, runs/one_rc2_train_binder.log)
./build/cordon-one train-core 2200 0.00075 runs/cordon_inf_v1_working.cinf --core runs/cordon_one_rc2_core.cinf
./build/cordon-one train-binder 2000 0.0012 runs/rc1_binder.cinf --binder runs/cordon_one_rc2_binder.cinf
# One-Exec: copy of frozen RC1 exec (identical SHA-256)

# Freeze, then evaluate
chmod 444 runs/cordon_one_rc2_{core,binder,exec}.cinf
sha256sum -c runs/SHA256SUMS_ONE_RC2.txt
./build/cordon-one eval-one --core runs/cordon_one_rc2_core.cinf --binder runs/cordon_one_rc2_binder.cinf --exec runs/cordon_one_rc2_exec.cinf
./build/cordon-one eval-one --core runs/rc1_core.cinf --binder runs/rc1_binder.cinf --exec runs/rc1_exec.cinf   # control

# Gate 7
sh bootstrap/build.sh && cmp build/cordon-stage2.cpp build/cordon-stage3.cpp
./build/cordon run inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_exec.cor tests/inf_proofs.cor
./build/cordon run inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor tests/cordon_one_proofs.cor
./build/cordon-one serve --port 18182 --max-reqs 7 --core runs/cordon_one_rc2_core.cinf --binder runs/cordon_one_rc2_binder.cinf --exec runs/cordon_one_rc2_exec.cinf
```

`runs/rc1_*.cinf` are local symlinks to the frozen RC1 checkpoints in `/workspace/cordon-inf/runs/` and are not committed. The `.cinf` checkpoints themselves stay out of git.
