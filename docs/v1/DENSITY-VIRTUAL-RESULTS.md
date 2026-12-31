# Density Engine 6 — VIRTUAL PARAMETERS: Results

Branch `density/virtual` · Gate **G-D5** · Claim type **(a) LOSSLESS**
Run artefacts + logs: `/root/cordon-diagnosis/runs/vp-realmodel/`
Recovery: `/root/cordon-diagnosis/runs/engines/RECOVERY-DENSITY-VIRTUAL.md`

## What this engine is

Mission-03 paging applied to the real model (s90163, 19,692,080 unique
learned params), not redesigned: the served INT8 artefact `weights.bcq`
(20,616,001 B, sha256 fd455c3d8bbbc6210d052fae9f7ecdce2b6a6dc2a597c76af0c4bfe28ac7db86)
is split into 80 per-tensor chunks, each a byte-exact substring of the
artefact, content-addressed by sha256 and bound by a manifest
(`tools/vp/vp_store.cor`). The paged forward (`tools/vp/vp_lib.cor`,
`tools/vp/vp_bench.cor`) fetches chunks through a bounded LRU cache —
sha256 verified BEFORE admission, oversized refused — and dequantises
row-at-a-time inside the gemv, in the same accumulation order and the
same `(q*1.0)*s` arithmetic as the resident serving load. The resident
arm it is judged against is the estate's own serving path
(`bc_read_bcq -> bc_scatter -> bc_dequantise_model`) over the strict
50-item battery's neural modes (neural + neural-think, 100 ITEM lines).

Store accounting: 80 chunks 20,615,953 B + manifest 13,080 B =
**20,629,033 B stored** (single-file form `store.vpstore`, sha256
1150ff206640ef111318d9c6471939b2487f829ac8849cdf3e192f7a955b1a1c —
manifest + chunk files concatenated in manifest order, byte count
identical to the directory store's content sum).

Note on counts: the artefact's sections sum to 19,692,092 code elements;
the three kind-1 layers carry four 1-element placeholder sections each
(+12). Unique learned params = 19,692,080. Mission-03 counting
throughout: unique / stored / resident / generated are independent
numbers, reported side by side, never merged.

## G-D5 — verdict per check

| # | Check | Verdict |
|---|---|---|
| 1 | vp_store: per-chunk decode equality (80 chunks) | **PASS** — 80/80 |
| 2 | vp_store: reassembly sha256 == artefact sha256 | **PASS** |
| 3 | Gate mode: oversized chunk refused | **PASS** |
| 4 | Gate mode: flipped byte refused by hash before use | **PASS** |
| 5 | Gate mode: corrupted store refuses end-to-end generation | **PASS** |
| 6 | Gate mode: 2 MB sweep admits all 80 chunks; pinned never evicted | **PASS** |
| 7 | Full battery, paged (capacity 100,000,000) == resident, bit-for-bit, 100 ITEM lines | **PASS** — cmp clean; SCORE neural 1/50, neural-think 1/50 (== resident) |
| 8 | Full battery, reverse ordering, paged == resident, bit-for-bit | **PASS** — 100/100 ITEM lines identical (order-insensitive compare); cache hits 668,413 == forward run |
| 9 | Full battery under constrained capacity (2 MiB, eviction active) == resident | **FAIL** — see below |
| 10 | Resident battery reproduced (neural 1/50, neural-think 1/50, RSS 180,072 KB) | **PASS** — matches the rehearsal record for the BCQ artefact |

**G-D5 overall: the lossless claim HOLDS at capacities that admit the
working set (checks 1–8, 10) and FAILS under eviction (check 9).** The
engine is therefore a lossless paging mechanism only with the capacity
caveat stated in this document: below working-set capacity the paged
path does not refuse — it silently corrupts. That failure is recorded
here in full, not tuned away.

### Check 9 in detail — the eviction failure

Run: `vp_bench paged --capacity 2097152` (2 MiB; store working set
20,615,953 B, largest chunk 759,901 B), started 2026-12-31 04:31 GMT.
The first flushed output block contained 4 ITEM lines (neural ids 1–4).
Every one differs from the resident arm: `generated=1024` (the full
generation budget, no EOS) with garbage raw text, where the resident
arm's id=1 is `generated=2 raw=78`. Per-item latency 782,613–1,045,043
ms. No refusal was raised at any point: chunks still passed sha256
verification on load — the corruption is downstream of admission and
entirely silent.

The run was terminated by the closing agent after 4/100 lines
(≈57 min in): the check's verdict is determined at line 1, and the
remaining ≈96 lines at ~13–17 min each (≈21–27 h) could only produce
more garbage. The termination is recorded here and in the recovery
record; the partial output is preserved as
`runs/vp-realmodel/paged-constrained-failed-partial.txt` (4,096 B).

Isolation of the variable: the same binary and store, re-run at
capacity 100,000,000 with `--limit 2` immediately afterwards, reproduced
the resident ITEM lines exactly (`paged-sanity-100mb-limit2.txt`).
Capacity/eviction is the trigger; the store and binary are not.

Corroborating counters from the ~10%-capacity probe (below): 335,041
loads against 4,187 hits and 335,037 evictions for just 4 generations —
at small capacities nearly every access misses, reloads and evicts, so
readers operate in a cache that is being rebuilt under them constantly.

Suspected mechanism — stated as suspicion, not finding: a chunk is
evicted while a reader still holds a view of its codes (use-after-evict
in the cache path), so a gemv reads another tensor's bytes. At
full-store capacity `evictions=0` and the defect is invisible. The
gate-mode 2 MB sweep (check 6) passed because admission under eviction
works; generation under eviction was never exercised until this check.
No fix is attempted in this closeout; the defect is the result.

## Density — stored vs resident, side by side (Mission-03 counting)

| Measure | Bytes | Params/byte | Basis |
|---|---|---|---|
| Unique learned params | — | — | 19,692,080 |
| Stored (flat artefact `weights.bcq`) | 20,616,001 | 0.9552 | served INT8 artefact |
| Stored (VP chunk store, all-in) | 20,629,033 | 0.9546 | chunks + manifest, counted above |
| Resident, resident arm (FP32 dequantised) | 180,072 KB peak RSS | — | full battery, `vp_bench resident` |
| Resident, paged at full-store capacity | 44,000 KB peak RSS | — | full battery; cache_high 20,615,953 B of int8 codes; weights never FP32-expanded (FP32 form would be 78,772,468 B) |
| Resident, paged at ~10% capacity (2,061,595 B) | 44,592 KB peak RSS | — | limit-2 probe (STATS of `paged-10pct.txt`); outputs under the check-9 failure |

Two readings from the 10% probe deserve emphasis. First, its peak RSS
(44,592 KB) is essentially the full-capacity figure (44,000 KB): on
this runtime the ~44 MB is a process floor (binary, runtime, scratch),
not cache — shrinking the cache buys almost no further RSS. Second,
its cache counters expose the thrash: 335,041 loads against 4,187 hits
and 335,037 evictions for just 4 generations — at ~10% capacity nearly
every access misses, reloads from disk and evicts, which is both why
the probe's generations cost ~53 min each and the environment in which
the check-9 corruption occurs.

The VP win is resident, not stored: the store costs +13,032 B over the
flat artefact (+0.06%) and buys a **4.1× lower peak RSS** (44,000 KB vs
180,072 KB) by keeping weights in int8 code form and dequantising
row-at-a-time. The two densities are different numbers about different
things and are never merged.

## Latency — the honest cost

Per-answer latency from the full batteries' own LAT lines (100
generations each arm):

| Arm | Mean | Median | Max | Total generation |
|---|---|---|---|---|
| Resident | 661.64 ms | 394 ms | 9,886 ms | 66,164 ms |
| Paged (100 MB capacity) | 75,215 ms | 43,162 ms | 1,111,106 ms | 7,521,539 ms |

Ratio ≈ **114×** by total generation time (the reverse-ordering paged
run, on a quieter box, totalled 2,989,437 ms ≈ 45× the resident total —
the ratio is contention-sensitive; the resident arm ran at 02:02–02:13
GMT and the paged arms under sibling-engine load averaging 8–47 on a
12-vCPU box, so both arms' absolute times are inflated and the ratio is
reported as measured, not as a clean-room figure). The structural cause
is not contention: the paged forward dequantises per element in
generated code — ~19.7M extractions per token step — where the resident
arm reads pre-dequantised FP32. Two copy-semantics fixes during the
build (index-based in-place access; locals bound per row) removed the
worst of it; the remaining gap is the mechanism's price on this
runtime, and it is the reason this engine is a memory result, not a
serving candidate.

## Scope limit

The battery's assisted and workspace modes consume the neural
generations plus memory state and are outside this engine's paged
path; G-D5 covers the model's own forward (neural + neural-think),
which is what paging changes. Nothing here touches the served
artefact, the Seal snapshots, or the canonical lineage. EXPERIMENTAL.

## Guardian

Submitted to the Ratchet Guardian as candidate `s90163-vp-store`,
claim (a) lossless, on 2026-12-31 (record:
`/root/cordon-diagnosis/runs/density-guardian/record-s90163-vp-store.txt`;
ledger line in `docs/v1/DENSITY-LEDGER.md` of the guardian clone).

**Verdict: REJECTED** — on one ground only: battery non-inferiority.
The Guardian measured battery_neural = 1 and held-out NLL = 3.3219109
(loss delta vs the accepted artefact −0.00131, inside the +0.05
tolerance), and the claim-(a) decoded-hash check passed
(eval_model_sha256 == gate0 == the claimed source). But the ratchet
judges against the last ACCEPTED artefact, `s90163-int8g512`, whose
battery is 2; a battery-1 candidate is not non-inferior, so the
candidate was rejected and the accepted artefact stands unchanged.
That is the ratchet working as registered: this engine's contribution
is on the resident axis (RSS 44,000 KB vs 180,072 KB at equal outputs),
which the Guardian's acceptance rule does not price. The numbers —
including the check-9 caveat, which is stated in the submission
manifest itself — are in the ledger, which is what the ledger is for.

## Addendum (2026-12-31): Check 9 FIXED — eviction is now safe

Branch `density/virtual-eviction-fix` (from `dc830e8`), commit
`34bd6d6`. Full record:
`/root/cordon-diagnosis/runs/RECOVERY-VP-FIX-1231.md`.

**Root cause (proven, not suspected).** `vp_step_stream`
batch-ensured all 13 chunks of a layer, then read them with no
residency re-check. One layer of chunks is 3,393,639 B — more
than the 2 MiB test capacity — so the ensure loop itself evicted
earlier chunks of the same layer before their first use. A
tripwire build (residency asserts on every read path, logic
otherwise unmodified) fired on the very first read of layer 0:
`TRIPWIRE dequantise on NON-RESIDENT tensor l0.rms_mix`, inside
the first token step. Traced deterministically: ensuring w1
evicts wte; ensuring w3 evicts rms_mix, wq, wk; ensuring w2
evicts wv, wo, w_decay, b_decay, w_beta, b_beta, rms_ffn, w1 —
only w3+w2 are still resident when the reads begin, so 11 of the
layer's 13 tensors are consumed after eviction.
`bc_dequantise` of an emptied tensor writes nothing (stale
scratch); `vp_deq_row` indexes an empty codes array (garbage
weights). No read path checked residency, so the corruption was
silent — and invisible at working-set capacity, where
evictions = 0. It was not a held-reference use-after-evict; it
was ensure-batch-then-read with no residency guarantee at read
time. Gate mode's 2 MB sweep passed because admission is not
generation under eviction.

**The fix.** Residency is now a point-of-use property in
`tools/vp/vp_lib.cor`: every tensor is ensured immediately
before its read (`vp_must`, ensure-or-die), and every read path
refuses a non-resident tensor loudly — `vp_deq_row` /
`vp_deq_at` guard on entry, and whole-tensor dequantisation goes
through `vp_deq_whole`, which exits instead of leaving stale
scratch. Eviction can now only cost re-loads, or refuse loudly
when a chunk cannot be admitted; it cannot change an output
silently.

**Check 9 re-run (full battery, 2 MiB, eviction active): PASS.**
100/100 ITEM lines bit-identical to the resident arm (cmp
clean), SCORE neural 1/50, neural-think 1/50, under
loads = 660,241 and evictions = 660,237, rejected = 0,
cache_high = 2,078,985 ≤ capacity. Before the fix this run
produced garbage from ITEM line 1. The lossless claim is no
longer capacity-caveated: it holds at every capacity that can
admit the largest chunk (759,901 B); below that, admission
refusal is loud (gate check 1).

### Battery grade sheet — before / after the fix

- **CAPACITY (unchanged):** store 20,629,033 B (80 chunks
  20,615,953 + manifest 13,080) for 19,692,080 unique params =
  0.9546 stored params/B; source artefact 20,616,001 B.
- **FIDELITY:** at working-set capacity (100 MB): bit-identical
  100/100 before and after (after: loads = 80, evictions = 0,
  hits = 668,413 — the identical access count to the original
  run). Under eviction (2 MiB): BEFORE — silent corruption,
  FAILED; AFTER — bit-identical 100/100 under 660,237
  evictions. Fidelity is now unconditional.
- **RESIDENT:** paged peak RSS 43,252 KB (100 MB) / 44,496 KB
  (2 MiB) vs resident 179,888 KB, same-day pair (original pair:
  44,000 vs 180,072 KB) — the ~4.1× resident shrink stands.
- **DISCHARGE (unchanged by this fix — the remaining failing
  grade):** paged per-answer latency vs resident, full battery:
  original-day pair mean 75,215 ms vs 661.64 ms (~114×, heavy
  contention); eviction-fix-day pair mean 52,459 ms vs
  236.55 ms (~222×, quiet box; total gen 5,245,904 vs
  23,655 ms). The ratio moves with box conditions because the
  resident arm speeds up when the box is quiet and the paged
  arm's per-element dequantisation does not. The fix added no
  discharge cost (identical hit counts, same accumulation
  paths). This grade is now owned by the Discharge Engine
  follow-on (branch `density/virtual-discharge`): block /
  vectorised discharge under the same bit-identity lock.

Suite on the branch tip (fresh clone): ALL 130 TESTS PASSED;
COMPLIANCE: PASS. Gate mode: ALL 6 CHECKS PASSED.

## Addendum (2026-12-31): the Discharge Engine — discharge grade

Branch `density/virtual-discharge` (from the eviction-fix tip),
engine commit `430cfd3`. Andrei's framing: "If something is
slow, create an engine." The discharge path is now a distinct,
separately-gradable component — `tools/vp/discharge.cor`, the
Discharge Engine — the one path a battery's stored chunks take
back into arithmetic. Interface: `disch_row_into` (block row),
`disch_gemv` (fused matrix discharge), `disch_dot` (tied-head
row), each taking a validated chunk's codes + scales. The
battery keeps validation and residency (VP's guards, unchanged);
the engine itself refuses an empty chunk loudly. Any future
battery (generative, expert) discharges through the same
interface.

What the engine does: (A) fusion — each weight is extracted
once and accumulated immediately (no dequantise-into-buffer
then re-walk), with an incremental word/scale walker instead
of per-element division; (B) parallel column blocks in the
gemv (the bc_dequantise block pattern): disjoint output
segments, per-output accumulation still ascending-k, so every
value is the reference path's bit for bit. The estate
arithmetic is untouched: (q * 1.0) * (scale * 1.0) in f64,
rounded to f32, per product xv * (f32 weight). A dequantised-
weight cache was considered and rejected by design: it closes
the discharge gap only by surrendering the resident win.

**Fidelity (hard-locked, re-verified at every stage):** the
40-item subset was bit-identical after Stage A and after
Stage B; block width changes no values (outputs at CB 32 / 64
/ 128 pairwise identical). Full battery with the engine:
100/100 ITEM lines bit-identical to the resident arm, SCORE
neural 1/50, neural-think 1/50, hits = 668,413 (the original
access count). At 2 MiB with the engine: limit-10 run, 20/20
ITEM lines identical under 70,317 evictions, rejected = 0.
Gate mode: ALL 6 CHECKS PASSED.

**Discharge (the grade that was ~222×):**
- Subset A/B, same sitting, quiet box (load ~1.5–3), paged at
  100 MB, 40 items: pre-engine 651,144 ms gen; Stage A
  203,079 ms (3.2×); Stage B (CB=64) 45,714 ms — **14.2× the
  pre-engine path**. (CB=128: 118,966 ms; CB=32's timing run
  was load-contaminated and is not comparable.)
- Full battery, one chain, box saturated (load ~6–15, mission
  work on the same cores): paged gen 1,359,073 ms vs resident
  23,982 ms — ratio 56.7× under saturation (LAT means 13,591
  vs 239.8 ms/item).
- Quiet-box ratio: engine subset rate 1,143 ms/item against
  the resident subset rate 124.9 ms/item (resident timing is
  load-insensitive — full battery 23,655 ms quiet vs 23,982 ms
  saturated, within 1.4% — so the cross-sitting comparison is
  sound): **≈ 9×, down from ~222×** before the engine.
- Load sensitivity is part of the grade: the identical subset
  paged run took 321,739 ms at load ~4–9 — the engine is the
  most parallel consumer on the box (8–22 blocks over 12
  cores) and absorbs contention first, while the resident arm
  barely moves. A discharge ratio without its box load is not
  a measurement; both conditions are recorded here.

**Resident while discharging:** paged peak RSS 43,684 KB
(full battery) vs resident 179,880–180,088 KB — the ~4.2×
resident win is unchanged by the engine.

**What the remaining ~9× gap is made of:** per token step the
paged path re-derives ~19.7M weights from their codes — an
f64 scale-multiply and an f32 rounding per weight, every step
— while the resident arm reads ready f32 values and amortises
its single dequantise over the whole run. That re-derivation
is the structural price of the 4.2× residency win; the only
known way past it (caching dequantised weights) is the
rejected trade above. Within the engine's own terms, the
remaining levers are block geometry under contention and the
serial head/embedding rows (~2% of step cost) — neither
changes the order of the gap.

Suite on the branch tip (fresh clone `/root/cordon-disch-
verify`, stale /tmp/cordon-* cleared first): ALL 130 TESTS
PASSED, including test 76, the compliance gate. Full record:
`/root/cordon-diagnosis/runs/RECOVERY-VP-FIX-1231.md`.
