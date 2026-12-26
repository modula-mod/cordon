# CORDON-MISSION-03 — The One-Gigabyte Intelligence Runtime

Status: vertical slice IMPLEMENTED and measured (2026-12-26).
All implementation in Cordon: `runtime/packed.cor`,
`core/chunks.cor`, `core/memory.cor`, and the tools `pack`,
`pinfer`, `chunkify`, `pagebench`, `reason`, `bench03`.
Production and the running dense training job were not touched.

## What was broken, in the mission's own terms

The binary checkpoint loader expanded quantised weights into
f64 tensors: a smaller file never meant a smaller working
memory. CPAK1 fixes that — weights stay packed in residency and
the forward pass dequantises one weight row at a time into a
bounded scratch buffer. No f64 replica of any tensor exists at
any point (the pagebench pressure tests would catch one: results
stay bit-identical while residency is squeezed to 36%).

## The memory contract

`core/memory.cor` implements the mission's pools (350 MB core /
250 MB chunks / 250 MB context / 100 MB runtime, 50 MB headroom
never charged), with admission refusal, high-water marks and a
printed report. Independent check: every tool also prints the
kernel's own peak RSS (VmHWM from /proc/self/status). Packed-only
inference of the medium model peaks at ~5 MB (tiny) — the
contract's real test comes at scale, and the accountant is the
mechanism that will enforce it there.

## Benchmark table (this VM, AMD EPYC 9D25, shared vCPU)

Medium model (996,864 params, step 3000, evalproto-1 windows ×8,
prompt "Alice was"):

| path | heldout | deviation | eval ms | gen 40 ms | tok/s |
|---|---|---|---|---|---|
| f64 reference | 4.736843 | — | 4371 | 9991 | 4.0 |
| packed int8 | 4.738292 | +0.001449 | 238 | 1110 | 36.0 |
| packed int4 | 4.826944 | +0.090101 | — | — | — |
| paged int8 (50% cache) | 4.738292 | +0.001449 | 335 | — | — |

- Packed eval latency over 7 runs: p50 216 ms, p95 244 ms.
- Generation in a separate packed-only process: cold 1106 ms /
  warm 1128 ms per 40 tokens; warm time-to-first-token 46 ms
  (target < 1000 ms — met on this host).
- Paged run: peak resident payload 494,976 of 996,864 bytes,
  432 loads, 403 evictions, results bit-identical to resident.
- Retrieval: 200 canonical lookups over 50 records, avg 2.5 ms
  (target < 100 ms — met).
- Tiny model: packed int8 deviation −0.0000342; greedy token
  agreement with the f64 oracle 16/16; packed process peak RSS
  4,852 kB at 2,000 tok/s.
- Energy: **not measurable on this host** (no power telemetry) —
  reported as unmeasured, never estimated.

## Acceptance experiments (pagebench, 18 checks; reason, 6)

- Identical inputs on f64 vs packed: deviation measured per
  artifact, on its own bytes, after conversion (pack re-evaluates
  every artifact it writes).
- Multi-expert access beyond residency: 8 synthetic experts
  (32,768 payload bytes) served through a 12,288-byte cache;
  deterministic across fresh runs.
- Allocation pressure: oversized chunks refused at admission;
  pinned chunks never evicted; eviction never changes results.
- Corruption: one flipped payload byte → hash validation refuses
  the chunk before use, in-process and end-to-end.
- Retrieval reasoning: a governed new fact (zorblaxia/capital)
  becomes answerable with provenance while the model weights stay
  byte-identical; missing facts and a missing store both answer
  UNKNOWN.
- The dense control remains the reference oracle throughout.

## Artifact hashes

- medium step-3000 checkpoint (sha256):
  d6dc1133e0f49289a08508aeec226ec9566c835db718d70e7f6f44f360b308fd
- its packed int8 CPAK (sha256):
  9ce198c4c05e6fa858521bd2c6fba27544024c9baf96ff8d937d6a06c2cddf56

## Known limitations

- Packed v1 covers the dense absolute-position architecture;
  MoE/RoPE checkpoints are refused loudly (their packed path is
  future work, alongside the KV-cache stepper).
- The page cache is per-process and file-backed; no network
  chunk transport yet — local mechanism first, per the mission.
- Generation speed on the medium model (36 tok/s packed) meets
  the laptop research target on this shared VM, but the f64
  reference path (4 tok/s) is a tape-based training runtime, not
  an inference engine; comparisons are against Cordon's own
  oracle, as always.
- Retrieval is subject/predicate indexed (no embedding index).

## Next smallest meaningful milestone

A paged MoE packed path (expert chunks are the natural paging
unit) plus the ESSENCE-20T first milestone: the medium model as
a chunked specialist set beside the dense control, compared
under the same memory budget and evaluation protocol.
