# Pandora Oasis v0 — Experiment Report

Date: 2026-12-29. Branch: `cordon-one/first-useful`. Concept:
`PANDORA-OASIS-CONCEPT.md` (goal workspace) — Oasis is the next family of
Pandora: a living system of state above the frozen library, whose components
move, re-sort and re-order themselves, and which holds reconciliations of
conflicting sources as first-class state.

**Hard boundary, verified:** Oasis never writes to the library. SHA-256 of
`sources.txt`, `chunks.txt`, `chunkmeta.txt`, `index.txt`, `atoms.txt` and
`derived/artefacts.jsonl` taken before the build and after all cycles and
probe runs are **byte-identical** (`/srv/pandora-oasis/INPUT-HASHES-BEFORE.txt`
vs `INPUT-HASHES-AFTER.txt`). The live `pandora-db.service` was never stopped,
reconfigured or written to; it is the serving path throughout.

## What was built

| Piece | Where | Notes |
|---|---|---|
| State machinery | `tools/oasis_state.py` (Python, offline) | Precedent: `pandora_enhance.py`. Subcommands `build` / `recon` / `cycle N`. |
| Serving path + probe runner | `tools/oasis_probe.cor` (Cordon) | Local-file replica of the live client+service semantics; Oasis state is the only difference. |
| State directory | `/srv/pandora-oasis/` (98 MB total) | `state/` 51 MB; `cycles/` snapshots + logs; probe outputs. |
| Serving port | none | Oasis v0 serves only through the probe harness — deliberately not a second live service. |

**State store.** 205,700 components — 102,751 atoms, 102,731 chunks, 218
derived artefacts — each with identity, provenance (source + era), salience,
links and a position. Components reference originals by id; input hashes are
in `state/oasis_manifest.json`. 441,740 links: atom→chunk *discusses*
(headword term postings), derived→target *derived-from* (218/218 resolved),
chunk↔chunk *shares-rare-term* (terms with 2≤df≤12).

**Salience** (documented in the tool): base (atoms 100; chunks = top-3 term
IDF weights / 30; derived 50 + 40 if its ref resolves) + 8·log1p(corroboration)
+ 12·log1p(demand) + 15 if contested. Corroboration = distinct sources
discussing the subject (atom: sources containing the headword term; chunk:
sources containing the chunk's rarest term). Demand = the real query logs
(1,887 atom + 1,929 search queries), absorbed in three chronological tranches.

**Motion.** `cycle N` is one bounded pass that exits — no daemon. Cycle k
absorbs demand tranches 1..k, applies contested flags from cycle 2, and takes
one link-propagation step (salience diffuses 15% toward the neighbourhood
mean). Three cycles ran; per-cycle snapshots and logs are in
`/srv/pandora-oasis/cycles/`.

## Motion evidence

| Cycle | Components moved | Moved >1,000 places | Salience p50 → max |
|---|---|---|---|
| 1 (tranche 1) | 205,670 / 205,700 | 204,619 | 136.9 → 196.0 |
| 2 (tranche 2, +contested) | 205,584 | 74,372 | — |
| 3 (tranche 3) | 205,560 | 89,257 | 142.9 → 213.5 |

The head of the state stabilises as signals accumulate (top-20 overlap
cycle 2→3 is 17/20; cycle 0→3 is 0/20 — the pre-demand order is wholly
replaced), while the long tail keeps churning: most components sit in a dense
near-tie band, so small salience deltas swing ranks by thousands. Named
plainly: **position in the tail is close to meaningless at v0** — the motion
is real, but rank volatility there measures tie density, not insight.

## Reconciliation

Detector v0: for each Webster concept whose meaning carries numbers, find
chunks in other sources mentioning the headword, extract numbers near the
mention, and record a candidate conflict when the number sets are disjoint.

Funnel: 3,422 concepts with numeric claims → **16,906 candidate records**
(1,587 concepts) → 300 kept (ranked by evidence volume), covering 145
concepts in the serving state, 664 components flagged contested.

**Hand-check of a 20-record sample: precision 0/20.** Every sampled record is
a false positive, and the failure is systematic, not random: Webster meanings
are dense with *non-claim* numbers (sense numbers, Bible citations like
"Heb. xii. 21", cross-references), and book chunks are dense with page,
index, figure and citation numbers. Disjoint number sets near a shared
headword almost never indicate a factual conflict in this corpus. Examples:
"star-chamber" (atom's 1641 abolition year vs Pepys's plague counts),
"low" (pronunciation section numbers vs a thermometer reading of 28 in
Audubon — topically adjacent, still not a conflict).

Verdict on the detector: **the mechanism works end-to-end** (records are
first-class state with provenance, eras, agreed/contested fields; surfacing
works — below), **but detector v0 does not detect conflicts** and its records
must stay UNVERIFIED, as labelled. The v1 direction is claim extraction —
(subject, attribute, value) triples — so that "Star Chamber, abolished, 1641"
can be compared against another source's value *for the same attribute*,
instead of comparing raw number sets.

## Serving comparison (the experiment)

Method: the frozen probe sets, unchanged, answered (a) by the live Pandora
service through `tools/pandora_probe.cor` (re-run today) and (b) by the
Oasis path through `tools/oasis_probe.cor` — identical query understanding,
identical retrieval formula, identical abstention filter, identical 950-char
hit cap. The Oasis differences are only: passage ranking adds
`salience_milli / 2000` (0–106 points) to the base score, atom senses are
ordered by salience, and reconciliation records are surfaced as a marker.

| Set | Path | Answerable | Abstain |
|---|---|---|---|
| v1 (40) | (a) live Pandora | **24/32** | **8/8** |
| v1 (40) | (b) Oasis | **24/32** | **8/8** |
| v2 (120) | (a) live Pandora | **44/56** | **24/24** |
| v2 (120) | (b) Oasis | **44/56** | **24/24** |

Pass-1-only rates also identical (24/32, 43/56). Per-probe outputs are
literally identical except the recon markers: reconciliation surfaced on
5 of 88 answerable probes (v1: Declaration/self-evident, Federalist/union;
v2: Gibbon/Roman Empire, Hume/cause-and-effect, White/swallows) — surfaced
*with* the answer, never suppressing it, and the abstention floors (8/8,
24/24) are untouched.

**Why neutral:** the salience bonus is real (range 0–106) but nearly uniform
across chunks — median ≈ 88 — because it is dominated by the static IDF base
term, which is similar for most chunks. Within any single query's candidate
set it rarely discriminates. The named v1 lever is candidate-set-relative
salience (normalise within the retrieved set, or drop the static base from
serving salience so demand/corroboration dominate). It was *not* tuned in
this experiment: reporting the specified design's result is the point.

**Latency/resources:** Oasis probe load 1.0 s; ~26 ms/question amortised
in-process over 120 probes (the live service answers p50 0 ms / p95 4 ms
server-side with the DB resident — different measurement shapes, stated as
such). Peak RSS 416 MB, same class as the live service (~428 MiB). State on
disk 51 MB (98 MB for the whole Oasis directory including cycle snapshots).

## Honest verdict

- **Retrieval quality: NEUTRAL.** Identical scores on both probe sets,
  abstention fully protected. The living state neither helps nor hurts
  answers at v0 weights.
- **Reconciliation surfacing: WORKS mechanically, detector FAILS.** 0/20
  hand-checked precision. Records are labelled UNVERIFIED and should be
  read as "numeric divergence near a shared subject", nothing more.
- **State evolution: REAL but uneven.** A stable, signal-driven head;
  a tail whose positions churn on near-ties.
- **Doctrine: HELD.** Originals byte-identical; the live service untouched;
  motion is entirely in arrangement, never in evidence.

Oasis v0 is therefore a working *organisational* layer — a state that moves,
links and can carry reconciliation records — whose current signals are too
smooth to change what the library answers. The two named next levers are
candidate-set-relative salience and (subject, attribute, value) claim
extraction for reconciliation. Both are v1 work, not quiet retunes of this
experiment.
