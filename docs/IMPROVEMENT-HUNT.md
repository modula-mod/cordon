# Cordon Improvement Hunt — Findings

*Audit date: 2026-12-27. Scope: `~/workspace/cordon` at v1.8.4 / `13fd718`,
plus tonight's scratch reports under `~/workspace/*/REPORT*.md`.
Method: static reading only — no code changed, no suite run. Every
finding is evidenced against a file:line or a measured report.
Ranked by impact × confidence.*

---

## A. Correctness — artifact parsers trust their input, and the language gives them no safety net

### A1. Generated code has NO bounds checking, and every format loader indexes parsed words without arity checks
- **What:** Array/string indexing in generated C++ is a raw `(target)[idx]`
  (`compiler/cordon.cor:1935`); `ord_at` compiles to an unchecked
  `s[i]` (`bootstrap/seed.cpp:908`, same in the self-hosted codegen).
  `substring` clamps, but `to_i64`/`to_f64` silently return 0 on parse
  failure (`compiler/cordon.cor` runtime preamble, `cordon_to_i64` /
  `cordon_to_f64`). On top of that foundation, all three checkpoint
  loaders index split words with no length checks:
  - `runtime/lm.cor:866-911` (`lm_load`): `words[1]`, `words[2]`,
    `words[3 + w]` for `w < rank` — a truncated `param` line reads
    out of bounds (UB in C++: garbage or segfault, never a clean error).
  - `runtime/lm.cor:1285+` (`lm_load_bin`): same pattern,
    `words[3 + rank]`, `words[4 + rank]` unchecked.
  - `runtime/packed.cor` `pk_parse_header`: `ws[6]` on tensor lines
    guarded only by a *character* length check (`len(line) > 7`).
  - `core/chunks.cor:57-82` (`pk_open_paged`): lines guarded by
    `len(ws) >= 2`, then `ws[5]`…`ws[8]` are read for `chunk` lines
    and `ws[2]` for `merge` lines.
  - Neither `lm_load` nor `lm_load_bin` validates that a param's
    value count equals its declared shape product, nor that
    `width % heads == 0` — the checker enforces that rule on
    *declared* models (suite test "width % heads"), but a hand-edited
    or corrupted `.cmodel` bypasses it and loads with silently wrong
    attention geometry (`hd = width / heads` integer-truncates).
- **Why it matters:** Cordon's whole governance story assumes a bad
  artifact fails loudly. Today a corrupt or truncated checkpoint,
  CPAK or manifest produces undefined behaviour or silently wrong
  numbers instead of an error — the exact failure class the charter
  forbids ("silent caps are exactly what the charter forbids",
  STATUS.md v1.2.1, applied there to BPE; the loaders are the same
  shape of hole).
- **Scoped fix:** (a) arity + range validation in the three loaders
  and both manifest/chunk header parsers — reject with a named
  diagnostic; (b) loader consistency checks: shape-product vs value
  count, `width % heads`, vocab/seq sanity; (c) optionally a
  checked-index codegen mode for tools that parse untrusted files.
- **Cost:** M for (a)+(b); L for (c).

### A2. CPAK loader never checks its own magic or payload accounting
- **What:** `pk_load` (`runtime/packed.cor`) finds the payload by
  scanning for the literal `"ENDHDR\n"` anywhere in the file —
  the `CPAK1` magic line is written by `pk_save` but never verified
  on load. `pk_parse_header` never checks that the tensor payload
  lengths sum to the payload region's size, never checks
  `rows*cols` against the declared payload length for the tensor's
  bit width, and never rejects `bits ∉ {4, 8}` — while `pk_at`
  treats *any* non-8 bit width as 4-bit nibbles. A CPAK with a
  doctored header (bits=2, inflated rows) decodes to silently wrong
  weights and runs.
- **Why it matters:** CPAK is the serving format (the demo runs on
  it) and the unit the gate/govern machinery measures. The packed
  path's claim is "every packed artifact is re-evaluated on its own
  bytes" — but a malformed artifact isn't refused, it's misread.
- **Scoped fix:** verify the `CPAK1` magic; at load, assert
  Σ payload lengths == payload region size, per-tensor length ==
  expected bytes for (rows, cols, bits), and bits ∈ {4, 8}; refuse
  loudly otherwise. Add a suite test with a corrupted CPAK.
- **Cost:** S.

### A3. Chunk integrity covers the payload only — header metadata (scale, shape, bits) is unverified and overrides the manifest
- **What:** `chunk_write` computes `digest = sha256(pt.payload)`
  (`core/chunks.cor:15`) — payload bytes only. `pk_read_chunk`
  (`runtime/packed.cor`) validates payload size + payload hash
  against the manifest digest, then returns rows/cols/bits/**scale**
  parsed from the chunk's own header, unchecked. `pk_ensure` then
  installs that tensor wholesale (`pm.tensors[idx] = pt`),
  discarding the manifest's own rows/cols/bits/scale recorded at
  chunkify time (`core/chunks.cor` chunk line). A chunk with an
  honest payload and a tampered `scale` line passes validation and
  silently rescales a whole tensor's weights at inference.
- **Why it matters:** STATUS.md's MISSION-03 claim is "corruption
  is refused before execution" — true for payload corruption,
  false for metadata corruption. The page cache is the runtime the
  1 GB mission stands on; its integrity boundary has a hole exactly
  where a single float does the most damage.
- **Scoped fix:** either digest header+payload in `chunk_write`,
  or cross-check the chunk header's rows/cols/bits/scale against
  the manifest record in `pk_ensure` and refuse on mismatch.
  Suite test: tampered-scale chunk must be rejected (pagebench
  already has a corruption-refusal check to extend).
- **Cost:** S.

### A4. Small unchecked-arithmetic spots
- `route_expert` (`core/chunks.cor:88-95`) divides by `n_experts`
  with no zero guard (SIGFPE in generated C++ if a caller passes
  0). Internal callers only today. **Cost:** S (one guard + test).

---

## B. Truth over claims — the docs mostly pass their own audit; these don't

### B1. Stale numbers in STATUS.md / BOOTSTRAP.md
- `STATUS.md:10` says the compiler is "3,640 lines"; the file is
  3,881 lines (`wc -l compiler/cordon.cor`).
- `docs/BOOTSTRAP.md:80` says the seed is "~1,300 lines";
  `bootstrap/seed.cpp` is 1,092 lines.
- **Fix:** correct both; better, have the compliance tool print
  real line counts so the numbers can't drift again. **Cost:** S.

### B2. README layout section describes the v1.0 tree, not this one
- `README.md` Layout lists `runtime/` as "tensor.cor · lm.cor" and
  `tools/` as "govern.cor" only. The tree has 5 runtime files
  (incl. `lm32.cor`, `packed.cor`, `tensor32.cor`) and 24 tools.
  A new reader's map is wrong on first contact. **Cost:** S.

### B3. PANDORA-SCALE.md's "Running experiments" section lists finished experiments as running
- The closing section (headed "Running experiments (2026-12-26)")
  still lists robust scales, group-wise quantisation and entropy
  headroom as in-flight — all three completed, with results
  recorded *earlier in the same file* (fixed cliff, entropy
  verdict, frontier table at lines 227-231). Anyone reading
  top-to-bottom ends with a false status. **Cost:** S (close the
  section out or delete it).

### B4. Multimodal report ships a TBD verdict for a finished run
- `~/workspace/multimodal/REPORT.md:89-100`: the audio experiment's
  after-training loss and honesty checks are marked **TBD — run in
  progress**. The run has since finished (train loss 5.666 → 3.722
  by step 100 of 300, per `outputs/exp_audio.log`). The report —
  the artifact a reader trusts — still says "not measured".
  **Cost:** S (fill in from the log before this report is cited
  or pushed anywhere).

*Checked and clean: README's headline numbers (109× int4, 57×
int8, 6.44 → 2.73, −22.7% tied) all reconcile with STATUS.md;
PANDORA-SCALE.md's frontier and entropy tables match the scratch
reports they came from; ADR-004 states its own non-compliance
honestly.*

---

## C. Test coverage — the release gate doesn't cover some load-bearing tools

### C1. Twelve shipped tools have ZERO suite references
Verified by grep against `tests/run_tests.sh` (0 references to
`tools/<name>.cor` or the script name):

| Tool | What depends on it |
|---|---|
| `tools/cap2.cor` (1,585 lines) | CAP v2 — the **frozen** knowledge-store baseline (9,480,573 B, roundtrip sha-pinned) |
| `tools/cap.cor` (649) | CAP v1 |
| `tools/atoms.cor` (443) | the atom store the CBC/reasoning work reads |
| `tools/battery.cor` (559) | the CBC condenser — produces the batteries the arms experiment trains on |
| `tools/genquality.cor` (280) | the genqual battery runner — the capability yardstick itself |
| `tools/dataset.cor` (115) | prepared every dataset in `datasets/` |
| `tools/curriculum.cor` (287) | the verified synthetic curriculum |
| `tools/tokpack.cor` / `tools/tokproof.cor` | the .tokp token pack (CTP) and its proof tool |
| `tools/probe.cor` (301) | probing tool |
| `tools/learn_forever.cor` (212) | the autonomous learner (paused, but shipped and staged) |
| `tools/halving-loop.sh`, `tools/run-arms.sh` | the halving loop and the CBC arms runner — orchestration the results depend on |

- **Why it matters:** the suite is the release gate (CI + local).
  CAP v2 is a *frozen baseline* whose roundtrip identity is cited
  as evidence; nothing in the gate would catch a regression that
  changed its bytes. The genqual runner could drift and every
  capability number downstream would move silently.
- **Scoped fix:** add suite sections invoking the acceptance modes
  these tools already have (`cap2 verify` roundtrip + bench smoke,
  `genquality` against a known checkpoint with a pinned expected
  score range, battery condense on a fixture corpus with a
  manifest assertion, dataset prepare on a fixture). **Cost:** M.

### C2. The two operationally real declarations are never even checked
- `examples/lm_medium.cor` (the medium model's declaration) and
  `examples/lifecycle_medium.cor` (the real lifecycle declaration,
  per STATUS.md v1.6.0) have **0 references** in the suite — not
  even a `cordon check`, while six toy examples are checked.
  A syntax or checker change could break the real model's
  declaration and the gate would stay green.
- **Fix:** add both to the positive-check list. **Cost:** S.

### C3. No cross-runtime parity test between lm.cor (f64) and lm32.cor (f32)
- The suite trains the f32 LM and asserts only `heldout < 5.0`.
  STATUS.md v1.7.0 records that the f32 port flushed out a real
  silent-corruption bug (`t32sum_axis1` shape) — caught by luck of
  the port, not by a parity test. A subtler drift would pass
  today's threshold test.
- **Fix:** one short same-seed/same-data run on both runtimes,
  assert heldout agreement within a stated tolerance. **Cost:** S.

### C4. The suite is slow and two of its tests are brittle by construction
- 19 separate `cordon train` invocations plus a 3-stage bootstrap
  in one 465-line shell script; CI allows 60 minutes
  (`.github/workflows/cordon.yml:15`).
- The govern-candidate test depends on a *measured property of
  this corpus* — the comment in `run_tests.sh` says it outright:
  the 20-step candidate scores 5.075 vs the 60-step base's 5.477
  on the frozen corpus because "the tiny training corpus overfits
  quickly — measured, not assumed". Change the corpus or the
  tokeniser and the test flips without anything being broken.
  The f32-LM and MoE tests assert hard thresholds (`heldout <
  5.0`) on training outcomes — deterministic today, brittle under
  any legitimate numeric change.
- **Fix:** split fast gate (checks, proofs, governance) from the
  full gate; replace the corpus-property govern test with a
  constructed pair (train on two data slices engineered to order
  the scores). **Cost:** M.

---

## D. Performance leftovers (outside the core-speed track's tokeniser/encode/decode remit)

### D1. CAP lookup is a full linear scan, and the whole pack is loaded per invocation
- `cap2 get` (`tools/cap2.cor`, main) reads the entire pack file
  into memory, then decodes the **entire sense index sequentially**
  (every concept's varint entries) to find one concept's ordinals;
  the bench path scans the block directory linearly per lookup
  (`c2_bench`). Measured p50 4 ms / p95 5 ms — at 102,751 atoms
  and 200 blocks. The algorithm is O(concepts) per lookup and
  O(file bytes) per process start; at the library-v2 scale
  (~10× atoms) both grow linearly, and nothing in the design
  (hash-bucketed sense index, sorted directory + binary search,
  partial reads) exists yet.
- **Why it matters:** CAP is the knowledge half of the extreme
  rungs — retrieval in the loop calls this per query.
- **Fix:** bucketed/hashed sense index with per-bucket offsets;
  binary search over the block directory; read only the header,
  index bucket and target block. **Cost:** M.

### D2. Packed generation has no KV cache — full forward per token
- `pk_generate` (`runtime/packed.cor`) re-runs the complete
  forward over the whole window for every generated token.
  `docs/MISSION-03.md` Known limitations states it plainly: the
  KV-cache stepper serves only the dense path. At seq 256 the
  packed path pays ~256× the per-token attention cost of the
  cached path — this, not dequantisation, is the packed
  inference ceiling (cf. pinfer ~4-5 tok/s in
  `~/workspace/pandora-huff/REPORT.md:150-151`).
- **Fix:** port the dense KV-cache stepper to the packed forward
  (bounded tiles already exist). **Cost:** M/L.

### D3. PVQ dictionary execution: 0.97–2.56 tok/s vs CPAK's 4.0–4.26
- Measured in `~/workspace/pandora-vqrt/REPORT.md` (RAM/speed
  table): PVQ pays a bit-field index extraction + codebook gather
  per segment per matmul. The report itself names the lever —
  decode the index stream once at load into an i64 array
  (~+2 MB RAM) — deliberately not taken so the residency claim
  stayed pure. A pvq-speed track is already working this; the
  finding stands as the measured gap it must close, and B8/K256's
  teacher-forced agreement (13/128) is a capability caveat on the
  same page. **Cost:** M (in flight).

### D4. CPAK load and tensor lookup are linear scans with allocation churn
- `pk_find_marker` scans the whole file — including the binary
  payload — one `substring` comparison at a time (O(n) allocations
  on a multi-MB body; on a 1 GB-class artifact this is a real
  startup cost). `pk_find` is a linear string-compare scan called
  per tensor per layer per forward; `pk_row` allocates a fresh
  `Array<f64>` for every row of every matmul. Fine at 1M params;
  none of it survives contact with the 48M fixture unchanged.
- **Fix:** locate ENDHDR from the header side (bounded scan);
  resolve tensor indices once at load into a per-model index;
  scratch-buffer row dequantisation. **Cost:** S/M.

### D5. Demo serving pays process start + full artifact load per message
- `~/workspace/cordon-chat/chat_server.py:60-72`: every chat
  message spawns a fresh `pinfer` subprocess (20 s timeout,
  temp 0.8). No warm process, no resident model. It's the public
  face of Cordon and its latency floor is a cold start.
- **Fix:** a long-lived pinfer server mode (load once, prompt per
  request) behind the same HTTP shim — or fold into §F.
  **Cost:** M.

---

## E. Doctrine blockers (ADR-004) — scoped

| # | Blocker | Size of what exists | Replacement scope | Cost |
|---|---|---|---|---|
| E1 | `bootstrap/seed.cpp` C++ transpiler | 1,092 lines + `bootstrap/build.sh` (30) | Retires only when E2 lands: a Cordon-authored bootstrap chain must compile `compiler/cordon.cor` without the seed. Until then ADR-004 itself forbids claiming strict compliance — stated honestly in the ADR. Audit-only shrink is possible sooner. | L (gated on E2) |
| E2 | C++ code generation backend | The codegen half of `compiler/cordon.cor` (3,881 lines total) emits C++ and shells to g++ | Direct native code emission (machine code/object files), CPU first — ROADMAP v2.1 Accelerate target, feasibility from v1.9/v2.0. The single largest doctrine item; also removes the g++ dependency and the FMA/`-ffp-contract=off` class of reproducibility hazards (STATUS.md v1.3.0). | L |
| E3 | Shell orchestration | `tests/run_tests.sh` 465 + `tools/halving-loop.sh` 107 + `tools/run-arms.sh` 74 = 646 lines | The lifecycle construct is the native orchestration pattern. ADR-004 already schedules: halving loop → Cordon tool (v1.9), suite → Cordon-authored runner (v2.0). The arms runner should join that list explicitly — it currently isn't named in the ADR. | M |
| E4 | Python demo front-end | `~/workspace/cordon-chat/chat_server.py` (83 lines) + index.html | Performs no intelligence function (ADR-004 item 4) — all inference is the Cordon binary. Replace with a Cordon-served front end or retire when the demo next changes. Lowest risk of the four; highest visibility. | S/M |

---

## F. Serving path — what a governed upgrade to the entropy-int4 reference actually requires

The demo serves the int8 CPAK (`chat_server.py:11-13`: `model.cmodel`
+ `model.cpak` via pinfer). The designated high-fidelity reference —
entropy-packed int4, 374,225 B at +0.0727, 9,492 kB peak RSS
(`docs/PANDORA-SCALE.md`, entropy verdict) — **cannot be served
today**, for a concrete reason: the Huffman layer exists only in
tonight's scratch (`~/workspace/pandora-huff/`, an unpushed patch),
and the huff report itself notes the paged Huffman decode path is
"future work, not this" (`~/workspace/pandora-huff/REPORT.md:212`).
Scoped governed upgrade, in order:

1. **Ship the entropy layer**: land Huffman encode in the pack
   tool and load-decode in pinfer (resident bytes = uncoded
   artifact; the ~1.2 s one-time decode is measured and acceptable
   for a server that loads once — but see D5: the current
   per-message subprocess model pays it per message, so D5's warm
   process is a prerequisite for this to be a win, not a wash).
2. **Produce the artifact from m3000 with shipped tooling** (the
   scratch numbers must reproduce under the shipped pack path).
3. **Gate on the packed bytes**: `cordon gate` against evalproto-1
   with the int8 artifact's score as reference — promotion rules
   require the verdict on the exact artifact, held-out measured on
   its own bytes (the MISSION-03 discipline).
4. **Memory measurement**: VmHWM of the serving configuration
   recorded alongside (9,492 kB is the eval-path figure; measure
   the generation path that the demo actually runs).
5. **Atomic swap with rollback**: the demo channel's rule
   (publish only on frozen-eval improvement, atomic, hash-verified)
   with the current int8 CPAK and the tiny backup retained —
   the same pattern as the existing `model-tiny-600.bak` rollback.
6. **Record the serving-config difference**: the demo samples at
   temp 0.8 while all promotion evidence is greedy/frozen-loss;
   the upgrade record should say so rather than imply the served
   behaviour was itself gated.

**Cost:** M (dominated by step 1; steps 3-5 are existing machinery).

---

## G. Known measured weaknesses (collected, with their evidence)

### G1. genqual 0/16 — the capability gap is the programme's real bottleneck
- Both batteries score the medium model **0/16**; the f64 oracle
  itself scores 0/16 on genqual-1 (`docs/PANDORA-SCALE.md:85-86`).
  Every compression result tonight is fidelity *to a model that
  cannot yet answer the questions*. The verified synthetic
  curriculum (in flight) is aimed here; until it moves, params/byte
  gains are gains in storing weakness compactly. **Cost:** L
  (programme-level, not a patch).

### G2. genqual prompt protection is procedural only
- `docs/genquality-battery.md:17-20` states it honestly: "the
  protection is procedural, recorded here — the toolchain's
  hash-based isolation covers corpora, not prompt sets." Nothing
  stops a future corpus build from ingesting the battery prompts
  and silently invalidating the yardstick.
- **Fix:** add the battery prompt/answer hashes to the trainer's
  isolation refusal list, the same mechanism as the frozen corpora.
  **Cost:** S.

### G3. Battery vocabulary coverage: 37% keyed vocabulary
- `docs/CBC.md:50-56`: the reserve battery (5,913,090 B) holds
  "37% keyed vocabulary" and the doc's own verdict is "Better
  than the unprotected battery, **not yet preservation**" —
  reserve selection still works at line level. The three-arm CBC
  experiment reads on this battery; a battery missing ~63% of
  keyed vocabulary caps what arm C can prove.
- **Fix:** coverage-aware selection (the v2 fix already
  identified in the CBC work): select by concept coverage first,
  bytes second. **Cost:** M.

### G4. Video MLP rollout drift
- `~/workspace/multimodal/REPORT.md`, Experiment C: per-frame
  rollout MSE grows 0.0336 → 0.1403 over 8 frames and saturates;
  the predicted circle "progressively blurs and loses the exact
  trajectory". The report's own conclusion: a sequence model with
  temporal state is the next step, not more MLP. **Cost:** M.

### G5. Tokeniser checkpointing: standing rule, still unimplemented
- `docs/ROADMAP.md:148-163`: Andrei's rule (checkpoint merges,
  corpus hash, sampler state, progress — durable storage, verified
  resume) is recorded with "Status: rule recorded; implementation
  is future work". The cost of the gap is already paid twice:
  ~64 CPU-min lost in the 2026-12-26 restart, ~44 more in the
  second. Every long training job until this lands carries the
  same restart risk. **Cost:** M.

---

## H. Small things

- **H1. cordon-visual status is v1 and stale.** 
  `~/workspace/cordon-visual/site/status.v1.json` is dated
  2026-12-26, head `13fd718` — it predates tonight's entropy
  verdict, the PVQ runtime, the 20–50 frontier and the deep-VQ
  results. The public page's "real core state" is one night old.
  Regenerate as v2 from PANDORA-SCALE.md's numbers. **Cost:** S.
- **H2. CI status for v1.8.3 / v1.8.4 was never confirmed.** The
  workflow exists (`.github/workflows/cordon.yml`, suite as
  release gate) but no one has read the Actions result for the
  last two releases. One `gh api` call settles it. **Cost:** S.
- **H3. No LICENSE file.** The repo root has none. This is
  Andrei's decision to make — flagged, not picked. **Cost:** —
  (decision only).
- **H4. A4's `route_expert` zero-divisor** (see §A4). **Cost:** S.

---

## Recommended top 5, in order

1. **Harden the artifact loaders (A1 + A2).** One programme:
   arity/range validation and consistency checks in `lm_load`,
   `lm_load_bin`, `pk_parse_header`, `pk_open_paged`; CPAK magic
   + payload accounting. This is the difference between "corrupt
   artifact → clean refusal" and "corrupt artifact → undefined
   behaviour", and every other claim in the repo quietly assumes
   the former. (M)
2. **Bind chunk metadata into chunk integrity (A3).** A one-float
   hole in the page cache's trust boundary, with the fix and the
   test both small. Close it before the paged runtime grows.
   (S)
3. **Bring the untested load-bearing tools under the gate (C1 +
   C2).** CAP v2's frozen-baseline evidence, the genqual runner,
   the battery condenser, the dataset tool — plus a `check` for
   the two real declarations. The gate should cover what the
   programme's claims rest on. (M)
4. **Make genqual protection toolchain-enforced (G2)** — and
   keep G1 in frame while doing it: the yardstick is only worth
   defending because capability is the bottleneck; protect the
   measurement with the same hash-isolation machinery that
   already protects the frozen corpora. (S)
5. **Index the CAP store before it grows (D1).** Library v2 is
   ~10× the atoms; a linear-scan lookup that is 4 ms today is
   the retrieval path's ceiling tomorrow, and retrieval is half
   the extreme-rung architecture. Cheaper to fix at 200 blocks
   than at 2,000. (M)

*Runner-up, first reserve: the governed entropy-int4 demo
upgrade (§F) — high visibility, fully scoped, waiting only on
shipping the Huffman layer and the warm serving process (D5).*
