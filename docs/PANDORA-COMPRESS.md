# Pandora Compress — two-layer compression, measured

Workstream E, Pandora Phase 2 (2026-12-29). All numbers below are
measured on the VPS against the live corpus unless a section is
explicitly labelled PROJECTION. Tooling (experiment-grade, Python):
`tools/pandora_compress/` (`pack.py`, `build_pidx.py`,
`paged_server.py`, `probe_eval.py`, `burst.py`, `latstats.py`,
`pack_report.py`). Artefacts on the host in `/root/pandora-compress/`.

## The two-layer discipline

Pandora Compress is two layers with different rules. Confusing them is
the failure this design exists to prevent.

- **Lossless layer — the truth.** Original texts, atoms, chunks,
  chunk metadata and sources, packed in independently compressed,
  line-aligned blocks (format `PCAPX/1`, in the spirit of the CAP v2
  pack + CIDX index used by the Knowledge Atoms store). Every block
  carries its own sha256; every file carries its sha256; pack → unpack
  must reproduce the original files **byte-identically, proven by
  hash**. This layer is what citations point at. It is served paged:
  only the blocks a query touches are decompressed, into a bounded
  LRU cache (MISSION-03's content-addressed page-cache discipline).
- **Semantic layer — derived, lossy, never cited.** Summaries,
  glosses, tags, dedupe and indexes built *from* the lossless layer
  (the inverted index, and the derived artefacts in
  `/srv/pandora-db/derived/` built by the semantic workstream). It may
  be wrong, stale or regenerated; it is never evidence. Every semantic
  artefact carries a reference back to a lossless original, and any
  answer shown to a consumer is quoted from the lossless layer, not
  from a summary of it.

Four-state doctrine (Andrei, 2026-12-29): **UNKNOWN** (the service
answered; nothing is there), **UNVERIFIED** (evidence exists, not
proven), **UNAVAILABLE** (the service/source could not be reached or a
store operation failed) and **DENIED** (policy refused) are four
different states. The paged path honours this in code: a block-fetch,
hash or decompression failure returns HTTP 503 with
`{"state":"UNAVAILABLE", ...}` — it is **never** serialised as an
empty result. The probe evaluator counts UNAVAILABLE separately and
never scores it as UNKNOWN; an accuracy comparison is valid only when
the paged path's empties are genuine. (This fired for real during the
work: an early 64 KiB-block pack split three over-long index lines
across blocks and three probes came back UNAVAILABLE — counted
separately, diagnosed, the packer fixed so lines are never split, and
the measurement re-run clean. See below.)

Frozen-eval exclusion: the packer hashes every input and refuses any
file whose sha256 starts with the heldout (`1fbc3321…`) or audit
(`410064df…`) prefixes of evalproto-1. No input matched; the gate ran
on all 5 serving files and all 106 library texts packed below.

## Lossless layer — measured

Originals hashed before any work and re-hashed after: **identical**
(sha256 of `chunks.txt`, `chunkmeta.txt`, `index.txt`, `sources.txt`,
`BUILD.txt` and staging `atoms.txt` unchanged; the live
`pandora-db.service` was never restarted or modified).

| file | raw bytes | packed (256 KiB blocks) | ratio |
|---|---:|---:|---:|
| atoms.txt | 18,980,337 | 5,559,161 | 0.2929 |
| chunks.txt | 92,056,530 | 34,728,514 | 0.3773 |
| chunkmeta.txt | 3,609,732 | 1,231,776 | 0.3412 |
| index.txt | 69,765,987 | 24,182,387 | 0.3466 |
| sources.txt | 18,279 | 7,834 | 0.4286 |
| **total** | **184,430,865** | **65,812,042** (incl. directory) | **0.3568** |

- Round-trip proof: `pack.py verify` unpacks every block, checks each
  block sha256 and each whole-file sha256 — **PASS**, all five files
  reproduce their original hashes exactly (atoms
  `ac218ccf…`, chunks `bbd71b98…`, chunkmeta `ceb2eafe…`, index
  `0a8cf2e9…`, sources `dbda2f38…`).
- Serving sidecar index (`.pidx`: term → block+offset, concept →
  blocks, per-ordinal metadata locators, synonym links):
  5,092,850 B. **Total lossless footprint: 70,904,892 B = 0.3845 × raw
  (2.60×).** Pack sha256 `65e2af40aece8370…`.
- A 64 KiB-block variant packs to 67,840,396 B + 5,051,404 B sidecar =
  0.3952 × raw — slightly larger, lower per-query decompression cost;
  both variants were measured for latency below.
- For reference, the pre-existing CAP v2 atoms-only pack is
  9,480,573 B + 840,580 B CIDX = 0.5437 × atoms.txt; the new pack's
  atoms section (0.2929) supersedes it for storage, but the live
  service and its CAP tooling are untouched.

## Semantic layer — measured

- Inverted index (`index.txt`, 69,765,987 B raw / 24,182,387 B packed)
  is a retrieval structure derived from the chunks; it lives inside
  the lossless pack because the service consumes it byte-exactly, but
  it is regenerable from the chunks and is not itself evidence.
- Derived artefacts (semantic workstream, still growing): snapshot
  2026-12-29 15:18 UTC — `/srv/pandora-db/derived/` = **88,824 B**
  (artefacts.jsonl 87,401 B / 218 artefacts + rejected.jsonl 1,423 B),
  i.e. 0.048% of the raw corpus at today's summary density.
- Total system: raw 184,519,689 B (corpus + derived) → compressed
  footprint 70,993,716 B = **0.3847× (2.60×)**.

## Paged serving path — measured

Experiment server (`paged_server.py`) on **127.0.0.1:18779** — a
separate port, left running and labelled `paged-experiment`; the live
service on 18773 was not changed. It replicates `pandora_db.cor`
semantics exactly (IDF weights, freq cap 2, ≥2-distinct-terms +
discriminative-term abstention rule, atom term variants and synonym
links) but decompresses only touched blocks (LRU cache, cap 96
blocks). Sample atom and search responses were diffed against the
live service: identical hits, scores, texts and synonyms (JSON
formatting/key order aside).

Residency (decompressed corpus bytes held in the block cache ÷
184,430,865 raw corpus bytes):

| moment | residency |
|---|---:|
| idle after startup | 0.01% (18,279 B — sources block only) |
| after 1 atom query | 0.152% |
| after 1 atom + 1 search query | 1.97% |
| after full v1 probe set (64 KiB blocks) | 3.35% |
| after 1,569-query burst (64 KiB, cache-capped) | 3.37% |
| after full v1 probe set (256 KiB blocks) | 13.0% (cap = 96 × 256 KiB) |

Peak RAM (VmHWM): paged server **114,408 kB** after all workloads;
live service **455,236 kB** (it holds the whole corpus parsed in RAM).
The paged process also holds the sidecar index and the pack directory
in RAM (~76 MB at idle) — counted in its VmHWM, not in residency.

## Measurement matrix — measured

Probe sets: `tests/pandora/probes.txt` (v1: 32 answerable + 8
abstain) and `tests/pandora/probes-v2.txt` (v2: 56 answerable + 24
abstain; it appeared mid-workstream and was used for both paths).
Accuracy uses the `pandora_ask` client logic (definition intent →
atom, else search with the documented retry passes), replicated in
`probe_eval.py`. Burst = replay of the live query log snapshot
(1,569 atom/search requests) against each path.

| metric | live path (18773) | paged path (18779) |
|---|---|---|
| accuracy v1 | 23/32 answerable, 3/8 abstain | **23/32, 3/8 — probe-by-probe identical** |
| accuracy v2 | 39/56 answerable, 7/24 abstain | **39/56, 7/24 — probe-by-probe identical** |
| UNAVAILABLE during accuracy runs | 0 | **0** (genuine empties only) |
| latency, v1 probes (49 req) | p50 0.508 ms, p95 1.433 ms | 64 KiB: p50 4.371, p95 22.352 ms · 256 KiB: p50 6.068, p95 23.126 ms |
| latency, v2 probes (94 req) | p50 0.726 ms, p95 4.133 ms | 64 KiB: p50 9.145, p95 63.991 ms |
| latency, burst (1,569 req) | p50 0.466 ms, p95 1.370 ms, 0 errors | 64 KiB: p50 2.079, p95 18.246 ms, 0 UNAVAILABLE |
| peak RAM (VmHWM) | 455,236 kB | 114,408 kB |
| corpus residency at burst end | 100% (by design) | 3.37% |

**Admission verdict: STAYS AN EXPERIMENT.** Accuracy does not regress
(identical on both probe sets, zero UNAVAILABLE), and RAM/residency
are ~4× / ~30× better — but paged p95 latency (18–64 ms depending on
workload and block size) does **not** meet the single-digit-ms rule;
the live service's in-RAM postings remain faster. The tail is
cold-block decompression plus posting-list parsing in the experiment's
Python runtime; a Cordon-native paged reader with a parsed-postings
page cache is the obvious next step, not a tuning claim made here.
The live service keeps serving as-is; the coordinator decides any
future switch. The earlier UNAVAILABLE incident (3 probes, 64 KiB
line-split bug) is recorded above — after the packer fix the re-run
showed 0 UNAVAILABLE and identical accuracy.

## Scale demonstration — measured

The 106 prepared library-v2 texts behind the corpus
(`/srv/pandora-db/staging/pg*.txt`, incl. pg2680): raw **89,058,961 B
→ packed 33,307,414 B, ratio 0.3740 (2.67×)**, round-trip hash PASS
on all 106 files (pack sha256 `8cbe4a7d126583bd…`). Same order as the
serving corpus ratio — the compression is a property of the text
redundancy, not of the serving format.

## PROJECTION — 100 GB (not a measurement)

PROJECTION, built only from the measured ratios above. Assumptions:
future sources resemble library v2 in redundancy; the serving
structure factor (chunks + index + metadata per source byte) stays as
measured; atoms/dictionary does not scale with corpus size and is
excluded; semantic size scales with summary density, not bytes.

Arithmetic (measured inputs: texts ratio 0.3740; serving-raw ÷
source-raw = 184,430,865 ÷ 89,058,961 = 2.0709; pack+sidecar ÷
serving-raw = 0.3845; derived density today = 88,824 ÷ 184,430,865 =
0.048%):

- 100 GB raw source texts → lossless-packed texts: 100 × 0.3740 =
  **≈ 37.4 GB**.
- Built into serving form: 100 × 2.0709 = 207.1 GB raw serving →
  packed + sidecar: 207.1 × 0.3845 = **≈ 79.6 GB**.
- Semantic derived layer at today's density: 207.1 × 0.00048 ≈
  **+0.1 GB**. Sensitivity (assumption, not measurement): one ~400 B
  artefact per chunk at the measured ~1.15 M chunks per GB of source
  text would instead add ~46 GB per 100 GB — the semantic layer is
  cheap only while summaries stay sparse relative to chunks.

So the PROJECTION is: **100 GB of sources → ~37 GB as packed texts,
or ~80 GB as a complete packed serving system at today's structure
and summary density.** Different future redundancy (e.g. already-
compressed or highly repetitive sources) moves these numbers
directly; they are extrapolations of the ratios above, nothing more.

## End-state architecture

A small neural core plus a vast compressed Pandora. The core reasons;
Pandora remembers. Storage grows in the lossless layer (packed,
paged, hash-proven), retrieval structures and summaries grow in the
semantic layer (lossy, regenerable, never cited), and the serving API
— `pandora-db/1`: `/health`, `/v1/atom`, `/v1/search`, with the same
provenance, era labels and abstention semantics — **stays identical
for consumers** (Cordon One today, future Moliboos later) regardless
of which layer or which storage form answers underneath. A consumer
must never be able to tell, from the contract, whether a hit came
from RAM, from a paged block, or from a future store — only from the
four-state status of the answer, which is always named honestly.
