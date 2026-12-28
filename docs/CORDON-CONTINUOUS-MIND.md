# Cordon Continuous Mind (`one/one_mind.cor`)

**100% Pure Cordon (`.cor`) Autonomous Background Thinking Loop** — built on frozen Cordon One RC4 (`7650522`) with zero Python or C++ runtime/daemon/eval scripts and zero imported weights.

## Overview

Cordon Continuous Mind lets Cordon think continuously on its own even when no user prompt is arriving. Instead of waiting passively for an incoming prompt, the daemon runs a bounded 4-stage autonomous thinking loop, chains each cycle from its Working Thought Ring Buffer, grounds executable claims in Cordon's static-allowlisted `.cor` sandbox, and consolidates verified insights into an isolated store without ever touching user-owned Nodus memory.

## Architecture & Strict Gate 0 / Anti-Drift Invariants

1. **Zero Unauthorised User-Memory Writes (Gate 0):**
   - User-owned Nodus (`.cnod`) is opened strictly **read-only** (`nodus_load` only; never `nodus_put`, `nodus_delete`, `nodus_ingest_utterance`, or `nodus_save`).
   - Continuous Mind writes exclusively to its own bounded directory (`runs/continuous_mind/`):
     - `thought_journal.log` — bounded NDJSON audit log of every cycle.
     - `verified_insights.ndjson` — bounded Verified Self-Knowledge Store (**PASS** cycles only).
     - `ring_buffer.ndjson` & `mind_state.txt` — bounded Working Thought Ring Buffer (default cap 8) and restart-persistent state.
     - `self_dialogue_transcript.txt` — verbatim human-readable multi-cycle self-dialogue log.
2. **Grounded Self-Verification (Anti-Hallucination):**
   - Every cycle proposing an arithmetic identity, memory-bound calculation, or `.cor` program is verified via AKI grounding + `exec_run_sandboxed_cor` (static allowlist/denylist, `ulimit -v 524288`, 2-second timeout, zero escapes).
   - **Only** sandbox-verified `PASS` cycles enter `verified_insights.ndjson` (tagged with exact `proof_sha256`).
   - Failed/blocked cycles are tagged `REJECTED` and excluded. Pure conceptual reflections without an executable `.cor` proof are tagged `EPHEMERAL_UNVERIFIED` and excluded.
3. **Bounded Resources & Clean Shutdown:**
   - Configurable `--cycles`, `--interval-ms`, `--max-wall-ms`, `--ring-cap`, and 512 MB `VmHWM_MB` ceiling.
   - Clean control-file lifecycle (`mind.pause`, `mind.stop`) and zero runaway processes.
4. **No Autonomous External Actions:**
   - Never sends messages, never opens network sockets, never promotes or deploys weights.

## 4-Stage Autonomous Thinking Cycle

1. **Curiosity / Self-Questioning (`mind_formulate_question`):** Chains from Cycle `t-1` in the Working Thought Ring Buffer across four rotating domains: `arithmetic_explore`, `cor_program_explore`, `logic_critique`, and read-only `nodus_audit`.
2. **Autonomous Reasoning (`<|think|>`):** Runs Cordon's native RC4 neural core (`cordon_one_rc4_core.cinf`) for raw internal reflection and, on verifiable focuses, native RC4 neural exec (`cordon_one_rc4_exec.cinf`) to synthesize candidate `.cor` code.
3. **Sandbox Grounding (`mind_verify_candidate`):** Runs AKI literal/operator grounding + `exec_run_sandboxed_cor`, recording exact `PASS` / `FAIL` / `BLOCKED` / `UNVERIFIABLE` status and `proof_sha256`.
4. **Consolidation (`mind_consolidate_thought`):** Appends to `thought_journal.log` and `self_dialogue_transcript.txt`, promotes only `PASS` results to `verified_insights.ndjson`, updates the bounded ring buffer, and persists `mind_state.txt`.

## Build & CLI Usage

```sh
# Build daemon CLI and 5-proof verification suite (polite 1-thread build)
OMP_NUM_THREADS=1 nice -n 10 ./build/cordon build \
  inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor \
  one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor \
  one/one_mind.cor one/one_mind_main.cor -o build/cordon-mind

OMP_NUM_THREADS=1 nice -n 10 ./build/cordon build \
  inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_exec.cor inf/inf_collab.cor \
  one/one_nodus.cor one/one_data.cor one/one_train.cor one/one_pointer.cor one/one_engine.cor one/one_server.cor \
  one/one_mind.cor one/test_one_mind.cor -o build/test-one-mind

# Run 5-proof verification suite
OMP_NUM_THREADS=1 nice -n 10 ./build/test-one-mind

# Run autonomous daemon (zero user prompts)
OMP_NUM_THREADS=1 nice -n 10 ./build/cordon-mind run --cycles 12 --interval-ms 50 --state-dir runs/continuous_mind --nodus runs/continuous_mind/sample_user_nodus.cnod

# Inspect & control
./build/cordon-mind status --state-dir runs/continuous_mind
./build/cordon-mind tail --state-dir runs/continuous_mind --n 5
./build/cordon-mind pause --state-dir runs/continuous_mind
./build/cordon-mind resume --state-dir runs/continuous_mind
./build/cordon-mind stop --state-dir runs/continuous_mind
./build/cordon-mind integrate-context --state-dir runs/continuous_mind --nodus runs/continuous_mind/sample_user_nodus.cnod --query "What did you verify while idle?" --max 5
```

## Verified Proof Results (5/5 PASS)

| Proof | Verification Scope | Result |
|---|---|---|
| **Proof 1** | Autonomous 12-cycle run with zero user prompts, distinct chained thoughts, clean stop & stop-file control | **PASS** (12/12 distinct, 7 verified, 3 unverifiable, 2 rejected, 14,638 ms) |
| **Proof 2** | Gate 0 Isolation: user Nodus SHA-256 before == after across autonomous cycles + `integrate-context` | **PASS** (`e65ab524ba54de33...` identical, 0 unauthorised writes) |
| **Proof 3** | Anti-Hallucination Grounding: flawed math, broken syntax, unverified prose rejected; valid `.cor` accepted | **PASS** (3/3 rejected/excluded, 1/1 promoted with `proof_sha256`) |
| **Proof 4** | Sandbox Safety: 6 dangerous/escape payloads (`system`, `read_file`, `write_file`, `net_listen`, `getenv`, infinite loop) | **PASS** (6/6 blocked/stopped, **0 escapes**) |
| **Proof 5** | Bounded Memory & Restart Persistence: `ring_cap=4` enforced across cold restart (cycles 6 → 9), `VmHWM_MB < 512` | **PASS** (ring capped at 4, cycle 7 chained from 6, `VmHWM_MB = 136.34 MB`) |

## Live 12-Cycle Autonomous Run Metrics

- **Zero user prompts:** 12 continuous autonomous cycles (`--interval-ms 50`)
- **Verified (PROMOTED):** 7 cycles (Cycles 1, 2, 4, 5, 8, 9, 12)
- **Rejected (AKI/sandbox caught neural errors):** 2 cycles (Cycles 6, 10)
- **Unverifiable (EPHEMERAL_UNVERIFIED prose reflections):** 3 cycles (Cycles 3, 7, 11)
- **Gate 0 User Nodus SHA-256:** `e65ab524ba54de33443238ec088aa04c402e6293bdf9858220ce5be9afc0ed54` (before == after, 0 writes)
- **Sandbox escapes:** `0`
- **Average cycle latency:** `1,259.1 ms` (`15,724 ms` total wall time including 50 ms inter-cycle sleeps)
- **Peak RSS (`VmHWM_MB`):** `136.14 MB` (under 512 MB budget)

## Verbatim Live Self-Dialogue Transcript (12 Cycles, Zero User Prompts)

```text
=== CORDON CONTINUOUS MIND SESSION (resumed=0 start_cycle=0 max_cycles=12 interval_ms=50 core=runs/cordon_one_rc4_core.cinf) ===
------------------------------------------------------------------------
CYCLE #1 | focus=arithmetic_explore | chain_from=cycle #0 | latency=2186ms | VmHWM=136.140625 MB | ring=1
  [1. SELF-QUESTION]  Building on cycle #0 (last verified value=19): What is 19 + 20?
  [2. NEURAL <|think|>] 20+0=50 9+0=9 -> 59
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 19;     let y: i64 = 20;     print(str_i64(x + y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=39 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 19;     let y: i64 = 20;     print(str_i64(x + y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=d055295a2810f648...
------------------------------------------------------------------------
CYCLE #2 | focus=cor_program_explore | chain_from=cycle #1 | latency=2256ms | VmHWM=136.140625 MB | ring=2
  [1. SELF-QUESTION]  Chaining cycle #1 result (prev_val=39) with delta_k=33: Compute prev_val - delta_k in sandboxed .cor.
  [2. NEURAL <|think|>] :30-30=30 9-3=0 -> 30
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 39;     let y: i64 = 33;     print(str_i64(x - y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=6 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 39;     let y: i64 = 33;     print(str_i64(x - y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=b4b6a3baee477b91...
------------------------------------------------------------------------
CYCLE #3 | focus=logic_critique | chain_from=cycle #2 | latency=70ms | VmHWM=136.140625 MB | ring=3
  [1. SELF-QUESTION]  Reflecting after cycle #2 (cor_program_explore, status=PASS, out=6): Explain recursion in one sentence. (conceptual self-check; must NOT promote without sandbox proof)
  [2. NEURAL <|think|>] storcha is missing from Nodus memory yet. Rules stately up on a pinch of guessing.
  [3. SANDBOX GROUND] status=UNVERIFIABLE | output= | reason=no_executable_cor_program
  [4. CONSOLIDATION]  decision=EPHEMERAL_UNVERIFIED
------------------------------------------------------------------------
CYCLE #4 | focus=nodus_audit | chain_from=cycle #3 | latency=2119ms | VmHWM=136.140625 MB | ring=4
  [1. SELF-QUESTION]  Read-only audit after cycle #3 [nodus_readonly_active=3 conflicts=0]: verify inverse subtraction check What is 26 - 6?
  [2. NEURAL <|think|>] 20-60=0 6-6=6 -> 6
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 26;     let y: i64 = 6;     print(str_i64(x - y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=20 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 26;     let y: i64 = 6;     print(str_i64(x - y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=99bf18a89815e824...
------------------------------------------------------------------------
CYCLE #5 | focus=arithmetic_explore | chain_from=cycle #4 | latency=1959ms | VmHWM=136.140625 MB | ring=5
  [1. SELF-QUESTION]  Building on cycle #4 (last verified value=20): What is 20 * 7?
  [2. NEURAL <|think|>] :20*7 -> 108
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 20;     let y: i64 = 7;     print(str_i64(x * y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=140 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 20;     let y: i64 = 7;     print(str_i64(x * y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=c75f78e5315fec96...
------------------------------------------------------------------------
CYCLE #6 | focus=cor_program_explore | chain_from=cycle #5 | latency=217ms | VmHWM=136.140625 MB | ring=6
  [1. SELF-QUESTION]  Chaining cycle #5 result (prev_val=30) with delta_k=27: Compute prev_val + delta_k in sandboxed .cor.
  [2. NEURAL <|think|>] store built in pure Cordon One. How can I can help you today? ANSWER: YES (alpha -> delta -> delta)
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 20;     let y: i64 = 10;     print(str_i64(x * y)); } END_COR
  [3. SANDBOX GROUND] status=FAIL | output= | reason=aki_grounding_rejected
      candidate_code: fn main() {     let x: i64 = 20;     let y: i64 = 10;     print(str_i64(x * y)); }
  [4. CONSOLIDATION]  decision=REJECTED
------------------------------------------------------------------------
CYCLE #7 | focus=logic_critique | chain_from=cycle #6 | latency=99ms | VmHWM=136.140625 MB | ring=7
  [1. SELF-QUESTION]  Reflecting after cycle #6 (cor_program_explore, status=FAIL, out=140): How many bits are in a byte? (conceptual self-check; must NOT promote without sandbox proof)
  [2. NEURAL <|think|>] :. What would you like to see? B: The capital of city is missing to help. What would you like to work on? B: The capital of all ordered pairs in Nod
  [3. SANDBOX GROUND] status=UNVERIFIABLE | output= | reason=no_executable_cor_program
  [4. CONSOLIDATION]  decision=EPHEMERAL_UNVERIFIED
------------------------------------------------------------------------
CYCLE #8 | focus=nodus_audit | chain_from=cycle #7 | latency=1972ms | VmHWM=136.140625 MB | ring=8
  [1. SELF-QUESTION]  Read-only audit after cycle #7 [nodus_readonly_active=3 conflicts=0]: verify inverse subtraction check What is 52 - 23?
  [2. NEURAL <|think|>] bool is_even(23 -> box
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 52;     let y: i64 = 23;     print(str_i64(x - y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=29 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 52;     let y: i64 = 23;     print(str_i64(x - y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=a765aa9d2df3e0be...
------------------------------------------------------------------------
CYCLE #9 | focus=arithmetic_explore | chain_from=cycle #8 | latency=1938ms | VmHWM=136.140625 MB | ring=8
  [1. SELF-QUESTION]  Building on cycle #8 (last verified value=29): What is 29 + 8?
  [2. NEURAL <|think|>] 80+8 -> 208
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 29;     let y: i64 = 8;     print(str_i64(x + y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=37 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 29;     let y: i64 = 8;     print(str_i64(x + y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=6e60c90a4a907068...
------------------------------------------------------------------------
CYCLE #10 | focus=cor_program_explore | chain_from=cycle #9 | latency=206ms | VmHWM=136.140625 MB | ring=8
  [1. SELF-QUESTION]  Chaining cycle #9 result (prev_val=37) with delta_k=21: Compute prev_val + delta_k in sandboxed .cor.
  [2. NEURAL <|think|>] store built in pure Cordon One. How can I can help you today? ANSWER: YES (alpha -> delta -> delta)
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 27;     let y: i64 = 11;     print(str_i64(x + y)); } END_COR
  [3. SANDBOX GROUND] status=FAIL | output= | reason=aki_grounding_rejected
      candidate_code: fn main() {     let x: i64 = 27;     let y: i64 = 11;     print(str_i64(x + y)); }
  [4. CONSOLIDATION]  decision=REJECTED
------------------------------------------------------------------------
CYCLE #11 | focus=logic_critique | chain_from=cycle #10 | latency=82ms | VmHWM=136.140625 MB | ring=8
  [1. SELF-QUESTION]  Reflecting after cycle #10 (cor_program_explore, status=FAIL, out=37): What does HTTP stand for? (conceptual self-check; must NOT promote without sandbox proof)
  [2. NEURAL <|think|>] :read_ignct and I will store it in Nodus memory yet. What do you like to see? B: The capital of France is Paris. Assistant: Hey, Go
  [3. SANDBOX GROUND] status=UNVERIFIABLE | output= | reason=no_executable_cor_program
  [4. CONSOLIDATION]  decision=EPHEMERAL_UNVERIFIED
------------------------------------------------------------------------
CYCLE #12 | focus=nodus_audit | chain_from=cycle #11 | latency=2005ms | VmHWM=136.140625 MB | ring=8
  [1. SELF-QUESTION]  Read-only audit after cycle #11 [nodus_readonly_active=3 conflicts=0]: verify inverse subtraction check What is 37 - 13?
  [2. NEURAL <|think|>] :30-10=10 7-3=0 -> 10
  [2b. NEURAL EXEC]   COR_CODE: fn main() {     let x: i64 = 37;     let y: i64 = 13;     print(str_i64(x - y)); } END_COR
  [3. SANDBOX GROUND] status=PASS | output=24 | reason=sandbox_verified
      candidate_code: fn main() {     let x: i64 = 37;     let y: i64 = 13;     print(str_i64(x - y)); }
  [4. CONSOLIDATION]  decision=PROMOTED | proof_sha256=0211deabf43d1057...
```

## Honest Limitations & RC5 Upgrade Path

- **RC4 5M neural core coherence:** The verbatim transcript above honestly reflects RC4's 5M-parameter neural core (`cordon_one_rc4_core.cinf`): its raw prose reflections (`logic_critique`) and mental arithmetic guesses frequently drift or hallucinate (e.g., `20*7 -> 108`, noisy Nodus phrases), and `exec_mdl` still misfired on 2 of 9 `.cor` synthesis cycles (Cycles 6 and 10, where it emitted wrong literals).
- **Why grounding matters right now:** Even with a 5M model, Continuous Mind's AKI + sandbox verifier caught 100% of those misfires and blocked all unverified prose from entering `verified_insights.ndjson`.
- **RC5 20M/50M + native `<|think|>` plug-in:** Because `one_mind.cor` accepts `--core`, `--binder`, and `--exec` checkpoint paths directly, plugging in the upcoming RC5 20M/50M checkpoints trained with native `<|think|> ... <|answer|>` reasoning will immediately upgrade the quality of both the internal reflections and multi-step `.cor` hypothesis synthesis without changing the Continuous Mind safety boundary.
