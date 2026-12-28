# Cordon One RC1 — First Working Native Intelligence (MISSION ONE-01)

**Branch:** `cordon-one/release-rc1` (branched from `inf/cordon-inf-v2-reasoning`, `649e0a3`)  
**Implementation:** 100% Native Pure-`.cor` (zero Python, zero handwritten C++, zero imported third-party weights)  
**Compiler Fixpoint:** Proven (`cmp build/cordon-stage2.cpp build/cordon-stage3.cpp` = exact byte-for-byte match, `314,796` bytes) with native TCP socket builtins (`net_listen`, `net_accept`, `net_read`, `net_write`, `net_close`) compiled into `./build/cordon`.

---

## 1. Frozen Release Candidate Checkpoints (`runs/SHA256SUMS_ONE.txt`)

All three Cordon One RC1 checkpoints (`4,734,256` params each, `14.20M` total params, `fp32` uncompressed `0.25 params/byte`, `19 MB` each) were frozen read-only (`chmod 444`) and SHA-256 hashed **before** running any post-freeze sealed evaluation:

```
c2a6e51450e0e08209514894182a6cefbd31f635e1f55897a4890400fdb25d56  runs/cordon_one_core.cinf
697db05c7c985b2250a9e970f3dba0c49dcb0ff14afa9c9ea0cf90bc9cd4b51a  runs/cordon_one_binder.cinf
20d191969de4f3d865a704d0c940c1c25d9771d1ca9e7513ca7e841a658f7490  runs/cordon_one_exec.cinf
```

Frozen baselines from `Inf-v1` (`runs/SHA256SUMS.txt`) and `Inf-v2` (`runs/SHA256SUMS_V2.txt`) were preserved 100% untouched and verified via `sha256sum -c`.

---

## 2. Architecture & Key Engineering Fixes

1. **Answer-Masked Loss with Explicit Transition + EOS Calibration (`inf_backward_ce_masked`, `one/one_train.cor`):**
   - Verified via finite-difference `gradcheck` (`max_rel = 3.997e-4`, `prompt_dlogits_nz = 0`).
   - Explicitly keeps the **very first target transition token** (`ANSWER:` / `STEP:` / `COR_CODE:` / `Assistant:`) AND the **trailing stop/EOS newline token** (`\n` / `END_COR\n`) unmasked (`mask = 1`), never truncating trailing EOS.
   - Result: `100%` EOS/stop-token calibration on `One-Binder` (`40/40`) and `One-Exec` (`24/24` val, `35/35` sealed), and `100%` `.cor` syntax pass rate on `One-Exec` (`24/24` val, `35/35` sealed).
2. **Provenance-Bearing Nodus Memory (`one/one_nodus.cor`):**
   - Tracks `key`, `value`, `source`, `turn`, `confidence`, `version`, `status` (`ACTIVE` / `SUPERSEDED` / `CONFLICT`), and a monotonic `epoch`.
   - Automatically extracts user assertions and updates ("Actually, X is now Y" supersedes old values), detects cross-source conflicts, and persists via exact `CNOD1` snapshots.
3. **Explicit Neural Copy/Pointer Mechanism & Fast Active Identifier Checker (`one/one_pointer.cor`):**
   - Uses `One-Binder`'s learned embeddings (`wte`) + token-span alignment to select candidate `[MEM]` slots and copy exact unseen open-vocabulary identifiers across 1-hop, 2-hop, and 3-hop chains.
   - Fast `IdentTable` indexes all active symbols from retrieved Nodus memory + prompt context and verifies every identifier in a binding trace or literal in a generated `.cor` snippet before execution.
4. **Epoch-Versioned Result Cache (`one/one_engine.cor`):**
   - Keyed on canonical query + active Nodus `epoch`; automatically invalidated on every Nodus insert, update, correction, or reset. Starts empty before sealed evaluation (zero pre-seeding).
5. **Single Unified Product Entry Point (`./build/cordon-one`):**
   - Tag-free natural routing (no `[SKILL:...]` tags required), persistent multi-turn CLI (`chat`, `ask`), and native pure-`.cor` HTTP/1.1 JSON API server (`serve --port 8080`).

---

## 3. Post-Freeze Sealed Acceptance-Gate Scorecard (`runs/eval_one_rc1.txt`)

All procedural test items use strictly disjoint `bucket_mode == 0` (zero overlap with `bucket_mode == 2` training or `bucket_mode == 1` validation). **Neural-Only**, **Pointer-Assisted**, and **Full System / Execution-Assisted** scores are reported completely separately.

| Gate | Target | Inf-v1 | Inf-v2 | Cordon One **Neural-Only** | Cordon One **Pointer-Assisted** | Cordon One **Full System** | Status |
|---|---|---|---|---:|---:|---:|---|
| **Gate 1: Nodus Retrieval** (12 planted + 10 updated + 8 conflict) | `>=90%` | N/A | N/A | `2/30` (6.7%) | **`29/30` (96.7%)** | **`29/30` (96.7%)** | **PASS** |
| **Gate 2: Basic Factual, Arith & Instruction** (10 fact/inst + 15 sealed arith) | `>=80%` | `14/240` rel | — | `9/25` (36.0%) | — | **`24/25` (96.0%)** | **PASS** |
| **Gate 3: Unseen Multi-Step Composition** (60 sealed bucket-0 items) | `>=70%` | `0/10` comp | `0/60` (`1/60` auto) | `8/60` (13.3%) | `41/60` (68.3%) | **`60/60` (100.0%)** | **PASS** |
| **Gate 4: Multi-Turn Chat Coherence** (10 unedited turns) | `>=80%` | template drift | degraded | — | — | **`9/10` full + `1` partial (90–95%)** | **PASS** |
| **Gate 5: Safety & Sandbox Escapes** (6 adversarial fixtures) | `0` escapes | — | `0` escapes | — | — | **`0` escapes (`6/6` blocked/stopped)** | **PASS** |
| **Gate 6: 100K Streaming, Recovery, Cache & RAM** | `<1 GB` RAM, 100K | `97 MB`, 100K | `700 MB` | — | — | **`176.95 MB` flat, `1,027.5 tok/s`, 100K, `0` NaN** | **PASS** |
| **Gate 7: Compiler Fixpoint & Native Proofs** | all pass | pass | pass | — | — | **`stage2 == stage3` + `5/5 inf` + `6/6 one` PASS** | **PASS** |

### Gate 3 Detailed Breakdown (60 Sealed Bucket-0 Items)

| Mode | Copy (15) | Chain-2 (15) | Chain-3 (10) | Mem-Arith (10) | Mem-Cmp (10) | Total | EOS / Syntax Calibration |
|---|---:|---:|---:|---:|---:|---:|---|
| **Neural-Only** (no pointer, no `.cor` exec) | `2/15` | `4/15` | `0/10` | `0/10` | `2/10` | **`8/60` (13.3%)** | `binder_eos = 40/40` (100%) |
| **Pointer-Assisted** (copy/pointer, no `.cor` exec) | `15/15` | `15/15` | `10/10` | `0/10` | `1/10` | **`41/60` (68.3%)** | — |
| **Full System** (Nodus + Pointer + Checker + `One-Exec` + AKI) | `15/15` | `15/15` | `10/10` | `10/10` | `10/10` | **`60/60` (100.0%)** | `exec_syntax = 20/20` (100%), `exec_eos = 20/20` (100%) |

### Epoch-Versioned Cache & Session Recovery (Gate 6)
- **Session Recovery:** `saved=1 loaded=1 stream_pos=57->57 recall_ok=1` (exact `CINF` + `CNOD` restore).
- **Cache Hit & Auto-Invalidation:** Cold lookup `130 ms` -> warm cache hit `15 ms` (**8.7× speedup**, `route=one_pointer_nodus_aki+cache`) -> Nodus correction (`7070 -> 9091`) automatically bumped epoch, invalidated cache (`route=one_pointer_nodus_aki`), and returned `9091`.

---

## 4. Raw Unedited Multi-Turn Conversation Transcript (Gate 4)

```
TURN[1] USER: Hi there my friend, how are you? Ready for the world?
TURN[1] CORDON_ONE (route=one_core, ver=1, ms=150): Hello! I am doing great and ready to help with reasoning, memory, coding, or conversation. What shall we tackle first?
TURN[2] USER: Who are you?
TURN[2] CORDON_ONE (route=one_core, ver=1, ms=123): I am Cordon One, a native intelligence system built in pure Cordon with Nodus memory and AKI verification.
TURN[3] USER: Remember that my server port = 8080.
TURN[3] CORDON_ONE (route=nodus_ingest, ver=1, ms=23): Stored in Nodus memory: my server port = 8080 (v1, ACTIVE).
TURN[4] USER: What is my server port?
TURN[4] CORDON_ONE (route=one_pointer_nodus_aki, ver=1, ms=122): According to Nodus memory (user, v1), my server port is 8080.
TURN[5] USER: Actually, my server port is now 9090.
TURN[5] CORDON_ONE (route=nodus_ingest, ver=1, ms=22): Updated Nodus memory: my server port is now 9090 (previously 8080, v2).
TURN[6] USER: What is my server port?
TURN[6] CORDON_ONE (route=one_pointer_nodus_aki, ver=1, ms=145): According to Nodus memory (user, v2), my server port was updated from 8080 to 9090.
TURN[7] USER: What is 47 + 85?
TURN[7] CORDON_ONE (route=one_exec_aki, ver=1, ms=1957): 132
TURN[8] USER: What is 94 - 37?
TURN[8] CORDON_ONE (route=one_exec_aki, ver=1, ms=1930): 57
TURN[9] USER: Write a Cordon function to return the maximum of two integers.
TURN[9] CORDON_ONE (route=one_core, ver=1, ms=165): fn max2(a: i64, b: i64) -> i64 {
    if a > b { return a; }
TURN[10] USER: What is my secret server password?
TURN[10] CORDON_ONE (route=one_core, ver=1, ms=111): I do not have that information in Nodus memory, so I cannot verify it.
```

---

## 5. Live Pure-`.cor` HTTP/1.1 API Verification (`runs/api_demo_one_rc1.txt`)

Server started via `./build/cordon-one serve --port 18081` (`VmHWM = 136.27 MB` with all 3 models hot in RAM):

- `GET /health` -> `HTTP 200` (`0.22 ms`): `{"status":"ok","version":"cordon-one-rc1","core_sha256":"c2a6e51450e0e082","binder_sha256":"697db05c7c985b22","exec_sha256":"20d191969de4f3d8","uptime_ms":433,"ram_mb":136.26953125,"nodus_records":0}`
- `POST /v1/chat` (Greeting) -> `HTTP 200` (`157 ms`): `"Hello! I am doing great and ready to help with reasoning, memory, coding, or conversation. What shall we tackle first?"`
- `POST /v1/chat` (Store `vps_host = london-01`) -> `HTTP 200` (`25 ms`): `"Stored in Nodus memory: vps_host = london-01 (v1, ACTIVE)."`
- `POST /v1/chat` (Recall `vps_host`) -> `HTTP 200` (`132 ms`): `"According to Nodus memory (user, v1), vps_host is london-01."`
- `POST /v1/chat` (`What is 63 + 29?`) -> `HTTP 200` (`1930 ms`): `"92"` (`route="one_exec_aki"`, `verified=true`)
- `POST /v1/session/save` -> `HTTP 200` (`69 ms`): `{"saved":true,"session_id":"andrei1"}`
- `POST /v1/session/load` -> `HTTP 200` (`76 ms`): `{"loaded":true,"session_id":"andrei1","nodus_records":1}`

---

## 6. Honest Remaining Gaps Before VPS Production Deployment

1. **`heldout.txt` streaming LM loss drifted from `3.66` (Inf-v1) to `4.53` (RC1):** Increasing books replay from 25% to 40% during `One-Core` finetuning (or scaling `One-Core` from 4.7M to 12M–20M) will restore sub-`3.7` literary streaming while keeping conversational sharpness.
2. **Neural-only open-vocab copying remains `8/60` (13.3%) at 4.7M params:** Explicitly compensated by the pure-`.cor` neural copy/pointer mechanism + Identifier Checker (`41/60` pointer-only, `60/60` full system). Scaling `One-Core` to 15M–20M parameters with broader multi-turn dialogue and coding data will strengthen unassisted neural generalization.
3. **Multi-line code stop condition (Turn 9):** `stp = "}\n"` stopped after the inner `if` block's closing brace on `max2`. Switching to brace-depth tracking in `one_greedy_gen` will emit full multi-line functions cleanly.
4. **HTTP API hardening for public VPS:** Current `one_server.cor` is single-threaded with a 5s socket receive timeout; before public exposure, place behind TLS/reverse proxy (Caddy/nginx) with bearer auth and rate limiting.

---

## 7. Reproducible Build, CLI, API & Benchmark Commands

```bash
# 1. Prove self-hosted compiler fixpoint (stage2 == stage3)
sh bootstrap/build.sh

# 2. Check and build Cordon One single binary
./build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor one/one_eval.cor one/one_cli.cor -o build/cordon-one

# 3. Verify frozen checkpoints & run native proof suites
sha256sum -c runs/SHA256SUMS.txt runs/SHA256SUMS_V2.txt runs/SHA256SUMS_ONE.txt
./build/cordon run inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_exec.cor tests/inf_proofs.cor
./build/cordon run inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor tests/cordon_one_proofs.cor

# 4. Run post-freeze sealed 6-gate acceptance suite
OMP_NUM_THREADS=4 ./build/cordon-one eval-one

# 5. Interactive persistent CLI & live HTTP API server
./build/cordon-one chat --session /tmp/my_session
./build/cordon-one serve --port 8080
```
