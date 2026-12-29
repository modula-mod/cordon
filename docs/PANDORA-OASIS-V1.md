# Pandora Oasis v1 — making it real

*2026-12-29 · branch `cordon-one/first-useful` · state at `/srv/pandora-oasis/` ·
v0 report: `docs/PANDORA-OASIS-EXPERIMENT.md`*

Oasis v0 proved the state layer works and moves, and failed at two things:
its salience bonus was too smooth to change retrieval (serving NEUTRAL), and
its reconciliation detector had hand-checked precision 0/20 (number sets
fooled by sense numbers, citations and page numbers). v1 was ordered to fix
both, prove the improvement, and — only if the retrieval fix met its bar —
put Oasis into the live serving path.

**Headline: the state machinery is now real and runs unattended; the
retrieval fix did not meet its bar, so Oasis is NOT in the live serving
path; reconciliation now extracts real claims but its records still fail
the hand-check. All three results are measured, none is dressed up.**

Two boundaries from Andrei (2026-12-29 20:32) bind this build and are
implemented as mechanisms, not aspirations — anonymised signals only,
and separation from training. They are specified in §3.5; the short
version: the scheduled cycle consumes aggregate retrieval counts only
(threshold **25** events, §3.5), never query text, and no Oasis
mechanism triggers, feeds or is consumed by model training.

The hard boundary held throughout: the originals under
`/srv/pandora-db/data/` (plus the pinned atoms file and the derived
artefacts) are byte-identical before and after this work — SHA-256
verified (`/srv/pandora-oasis/INPUT-HASHES-V1-BEFORE.txt` vs
`INPUT-HASHES-V1-AFTER.txt`, all six hashes equal). The live
`pandora-db.service` was never stopped, restarted or reconfigured at any
point in v1.

---

## 1. Candidate-set-relative salience — bar NOT met (two mechanisms measured)

### The redesign

v0 added a global salience bonus (`ch_sal/2000`) to each hit. Because the
bonus was dominated by a near-uniform static IDF term, it almost never
changed an ordering. v1 changes both the signal and the normalisation:

* **Dynamic salience** (`tools/oasis_state.py`): each component's salience
  is split into a static part (the IDF base) and a dynamic part —
  corroboration + demand + contested, with the static part removed
  (`state/chunk_dyn_salience.tsv`, `state/atom_dyn_salience.tsv`). The
  dynamic part is what actually moves as the state lives.
* **Candidate-set-relative application** (`tools/oasis_probe.cor`): for
  each query, the abstention filter first produces the candidate set with
  base scores `B_i` (text score + source diversity). The dynamic salience
  is then normalised *within that set* to `rel ∈ [0,1]`, and the final
  score is `B_i + (bmax − bmin) · rel / 2` — the living state may reorder
  near-equals but cannot outvote a clearly better textual match.

### Results (frozen probe sets, unchanged; static baselines re-run and
matching Phase 2 / v0 exactly)

| path | v1 answerable (of 32) | v1 abstain | v2 answerable (of 56) | v2 abstain |
|---|---|---|---|---|
| static (live path) | **24** (pass-1 24) | 8/8 | **44** (pass-1 43) | 24/24 |
| mechanism 1: dynamic salience, set-relative | 23 (pass-1 23) | 8/8 | 44 (pass-1 43) | 24/24 |
| mechanism 2: link-graph-propagated demand | 22 (pass-1 22) | 8/8 | 38 (pass-1 37) | 24/24 |
| mechanism 1, after the v1 reconciliation refresh | 23 (pass-1 23) | 8/8 | 44 (pass-1 43) | 24/24 |

The success bar was: answerable improves on at least one set with **no**
regression on the other, abstention exactly 8/8 and 24/24. Abstention held
everywhere. Answerable did not improve anywhere: mechanism 1 costs one v1
probe (probe 32, Carroll's *Game of Logic* flips out of the top-5) and is
exactly neutral on v2; mechanism 2 (the one permitted iteration, a
different mechanism: demand propagated one step over the link graph,
`state/chunk_graph_salience.tsv`, same set-relative application) is worse
on both sets (−2 and −6). **There was no third attempt.**

### Why it fails — the honest diagnosis

Probe success is "expected substring in any of ≤5 hits from the right
source", so a bonus can only matter at the rank-5 membership boundary —
and at that boundary the demand signal is noise for these questions. The
demand in the state comes from ~3,800 real queries (Cordon-preview chat
plus one day of public traffic), whose subjects barely overlap the probe
subjects. Where demand is broad (422 demanded terms, mostly common words),
log-compression flattens it; where it is specific, it points at chunks the
probes are not asking about. The static IDF ranking is simply better
information for this corpus than the living signals currently available.
This is a data problem, not a formula problem: two structurally different
signals both failed the same way. Oasis ordering should be revisited only
when the query log is much larger and topically closer to the library's
use — or when a signal derived from the corpus itself (not from traffic)
can be shown to beat IDF on a held-out probe set offline first.

**Postscript — the privacy boundary supersedes the demand signal.** The
demand used above was derived from query *text* (the v0 build tokenised
the logs). Andrei's 20:32 boundary (§3.5) rules that derivation out for
ongoing learning: aggregate counts only. The scheduled cycle therefore
now suppresses the demand term entirely — dynamic salience runs on
corroboration + contested alone — and the text-derived demand state was
purged (102,799 entries discarded, §3). A post-purge state check (not a
third design attempt — the signal set is the one the boundary permits)
scores **v1 21/32, v2 43/56, abstention 8/8 and 24/24**: the compliant
signal is weaker still, by 2 and 1 probes. The bar was already unmet;
the boundary widens the gap, and that cost is recorded rather than
argued with.

## 2. Real claim extraction for reconciliation — mechanism shipped, records still fail

### The method (`tools/oasis_claims.py`, method label `sav-triples-v1.1`)

The number-set detector is replaced by (subject, attribute, value)
extraction. A claim must be an actual assertion:

* **event-year** — a governing verb from a closed list (born, died,
  founded, established, abolished, began, ended, discovered, invented,
  built, published, crowned, opened, completed, destroyed, settled,
  written, introduced, conquered, reigned…) with a 4-digit year before or
  after it; `b. YYYY` / `d. YYYY`; B.C. years kept in their own value
  namespace;
* **population** — "N inhabitants" / "population of N", with N as digits
  or number words ("thirty thousand" → 30000);
* **measure** — a number (digits or words) plus a unit, with a dimension
  noun (length/height/depth/width/distance/diameter/…) in the same text
  unit.

Exclusions are by construction: bracketed spans and page/figure/volume/
chapter spans are stripped before extraction; sense indices and citations
carry no listed verb or unit and cannot form claims. Atom claims take the
headword as subject, from its own meaning. Chunk claims require the
headword in the same sentence as the assertion, the sentence is skipped
if it mentions more than one candidate subject, a mention used as a
modifier (immediately followed by a capitalised name — "the Jesuit
Rotella") does not count, and a chunk-side mention must be capitalised
unless the concept already carries an atom claim. Two v1.0 lessons are
baked in as v1.1 rules: the "(YYYY–YYYY)" life-range pattern was dropped
(the range usually belongs to a person named inside the entry — Hegel for
"hegelian", Jefferson's presidency for "jeffersonian"), and unit words
themselves are excluded as subjects.

Yield: **876 claims** (238 atom-side, 638 chunk-side; 208 subjects with
atom claims) → **18 reconciliation records** over 10 concepts, where
v0 produced 300 records over 145 concepts from 16,906 candidate pairs.
The funnel is far stricter; what survives is mostly real assertions.

### Hand-check (42 items judged against their excerpts, strict
same-referent rule; full judgements in
`/srv/pandora-oasis/recon-v1-judgements.jsonl`)

* **Records: 0/18 correct.** Every record groups values that are not
  about one referent. The dominant failure is the *subject*, not the
  assertion: dimension and generic words become subjects — "distance"
  collects 90 measurements of different journeys, "length" collects a
  bird catalogue's body lengths, "mount" groups Mount Loa, Mount
  Wellington and Green Mount, "average" and "suppose" are a modifier and
  a verb. The two event records fail on event identity: a town founded
  *by* a Jesuit (1749) against the Society of Jesus's founding (1540);
  two different books published *at* Paris (1663, 1839). The closest any
  record came was "crocodile / length-feet": every position does concern
  crocodile size, but they are different individuals (one only
  "resembling the crocodile", one a juvenile), so it fails the strict
  rule and is recorded as a failure.
* **Individual claims: 6/24 correct (25%).** The correct six are exactly
  the shape the method wants — e.g. the Sulpician order "introduced …
  in 1791" into the United States; "In 1826 the Legislature abolished
  these…"; the conger eel that "grows to the length of ten feet";
  "Monteith, 47 miles in length". The failures are again mostly subject
  attribution (a depth beside Gibraltar credited to "captain"; a pole's
  length credited to "tree"; Eastbourne's length credited to "east"),
  plus two systematic value errors: ranges collapse to their upper end
  ("fifteen to twenty feet" → 20), and a ratio is read as a population
  ("one negro in 300 inhabitants" → inhabitants = 300).

The measured precision is recorded beside the records in
`state/claims_manifest.json` (`records 0/18, claims 6/24`), and every
record carries `"state": "UNVERIFIED"`, `"method": "sav-triples-v1.1"`.
The records are fenced as unverified candidates, exactly as ordered for
this outcome. The structural limit is now precise: regex-level extraction
can verify that an assertion exists, but it cannot establish
*coreference* — that two assertions are about the same entity — and
reconciliation is meaningless without it. A v2 needs entity-level
subjects (full proper-name mentions as first-class subjects, not just
dictionary headwords) and range-valued claims; until then the honest
precision of cross-source conflict detection on this corpus is ~0 at
record level and ~25% at claim level.

One visible consequence: with the v1 records keyed to 10 generic
concepts, the probe harness's reconciliation surfacing went from 5/88
probes (v0 records) to **0/88**. The surfacing machinery is unchanged;
the honest record set simply does not intersect the probe questions.

## 3. Continuous motion — scheduled, aggregate-only, verified

v0's cycles were bounded commands run by hand. v1's incremental cycle
(`tools/oasis_state.py next`) absorbs only the query-log lines appended
since the stored byte offsets (`state/demand_state.json`), recomputes
salience and dynamic salience, applies one propagation step, and writes
a compact snapshot (`cycles/state-{n}.tsv`, rotated, keep 8) plus a
per-cycle log (`cycles/cycle-next-{n}.log`). History is never
double-counted. **What a cycle may learn from those lines is strictly
bounded by the privacy mechanism in §3.5**: it extracts endpoint +
count fields only, aggregates them across sessions, and — because the
logs carry no per-component retrieved ids — the per-component demand
term is suppressed, so motion is driven by corroboration, contested
flags and propagation. Motion is input-driven: a cycle with no new
retrieval events and a converged propagation state is a no-op
re-affirmation (see the fire table below — cycles 6–7 moved 0
components, and that is the correct behaviour of a settled state, not
a failure to run).

The transition was not clean, and is recorded as it happened: the first
scheduled fire (20:30) ran the pre-refinement absorption (4 log lines,
query text tokenised — the v0/v1 experiment design). At ~20:35 the
aggregate-only code replaced it and a purge cycle ran: **102,799
text-derived demand entries were discarded**, the derived artefacts
`term_demand.json` and `dem_post.tsv` were deleted, and the aggregate
buckets were rebuilt from the full logs using counts only (3,991 DB-log
events and 87 public-log events absorbed as aggregates; 78 lines lacked
the permitted fields and were skipped, counted as a number). Every fire
since runs the aggregate-only cycle.

Scheduling: the job **`pandora-oasis-cycle`** runs every **30 minutes**
(goal-owned under the Cordon goal, created 2026-12-29). Each run executes
exactly one bounded cycle through `modula-agent-run` at `nice -n 10` —
the VPS memory-guard discipline (agent slice, capped) applies to every
fire; nothing runs as a system service. Serving processes load Oasis
state at startup, so continuous motion evolves the state continuously
while a running server picks it up on restart — stated plainly because
it bounds what "live motion" currently means.

Verification (fires observed on the box, 2026-12-29):

| cycle | when | how fired | result |
|---|---|---|---|
| next-4 | 20:30 | scheduled (pre-refinement code) | 4 lines absorbed the old way; superseded by the purge |
| next-5 | 20:35 | manual purge run | aggregate rebuild from all 4,078 log lines; 102,799 legacy entries purged; **205,655 components moved, 204,547 by >1,000 positions** |
| next-6 | 21:00 | **unattended (cron)** | aggregate-only; 0 new lines; buckets 2 released / 2 suppressed (9 events); moved 0 |
| next-7 | 21:30 | **unattended (cron)** | aggregate-only; 0 new lines; same accounting; moved 0 |

The state change is hash-visible: `components.tsv` went from the
pre-schedule cycle-3 hash (`77045f53…`) to the post-purge hash
(`e27ebb66…`), and per-cycle snapshots `state-5/6/7.tsv` are on disk.
Cycles 6–7 changed nothing further — no retrieval traffic arrived in
that window (the logs grow only when the library is actually queried)
and propagation had converged — so the honest statement is: the
schedule fires, the accounting runs, and the state moves when its
inputs move. It does not churn for show.

## 3.5 The two boundaries (Andrei, 2026-12-29 20:32) — implemented

### A. Anonymised signals only

Oasis learns from anonymised retrieval signals — what was retrieved,
which components were demanded, aggregate counts — never from the
content of private Cordon One or Moliboo conversations. Private
conversations must never be absorbed into shared knowledge: Pandora is
the shared layer, Nodus holds private memory, and the two never merge.
The audit found the pre-refinement cycle non-compliant in design (it
tokenised the query-text field of the Pandora DB log), and found that
neither log carries per-component retrieved ids — the DB log
(`/srv/pandora-db/logs/queries.jsonl`) has fields `ts, ep, q, hits, ms`;
the public log (`/srv/pandora-public/logs/public-queries.jsonl`) has
`ts, ip, kind, detail, count, surface`. The implemented mechanism:

1. **Aggregate across sessions.** The cycle consumes aggregate
   retrieval counts only, accumulated across all sessions into buckets
   keyed by (log, endpoint). The exact signal fields consumed are:
   DB log — `ep`, `hits`; public log — `kind`, `count`, `surface`.
   Extraction is by targeted field patterns on the raw line: the
   query-text fields (`q`, `detail`) and the client identifier (`ip`)
   are **never deserialised**, stored, logged or derived from.
2. **No identifiers.** No user identifier and no session identifier is
   read or retained anywhere in the pipeline or the state. The
   persisted signal state (`state/demand_state.json`, format
   `aggregate-v2`) contains only bucket counts, byte offsets, the
   threshold and suppression counters — verified by inspection after
   the purge run.
3. **Rare-query suppression, threshold = 25.** A bucket may influence
   shared state only once it aggregates **≥ 25 independent retrieval
   events**. Sub-threshold buckets are counted and reported in every
   cycle log as numbers only. At the purge cycle the accounting was:
   4 buckets total — `db:atom` (1,953 events) and `db:search` (2,038
   events) released; `pub:public:search` (7 events) and
   `pub:public:atom` (2 events) **suppressed: 2 buckets, 9 events** —
   counted, never read. Because released buckets carry no per-component
   ids, their only present effect is as logged activity totals; the
   per-component demand term stays zero. Rare and one-off retrievals —
   precisely the private ones — cannot move shared rankings under this
   mechanism, by construction.

### B. Separation from training

Oasis's scheduled movement is organisation only. The mechanisms are
physically separate: the cycle binary reads the library originals, the
query logs and its own state, and writes only inside
`/srv/pandora-oasis/`; it has no code path that triggers, feeds or
configures any training run (no trainer invocation, no dataset or
checkpoint writes, no shared writable state with the training tree);
and no training process consumes Oasis state as a training input —
verified by searching the Cordon tree and the V1 training workspace for
references to the Oasis state: the only hit outside the Oasis tools
themselves is a documentation copy, not a consumer. This separation is
consistent with the standing autonomy position (autonomy disabled,
2026-12-29 20:28): nothing in Oasis moves a model.

## 4. Integration — NOT integrated, by the bar's own rule

Step 4 was conditional: integrate only if step 1 met its bar. It did
not. **The live Pandora serving path is unchanged**: `pandora-db.service`
still serves the static ordering behind the same API contract
(`docs/PANDORA-DB-API.md`), was never restarted during v1, and its health
endpoint answers normally (106 sources, 102,751 atoms). There was
nothing to roll back — the static path was never left. The public
surface and the Cordon preview's Pandora route are untouched and remain
as verified in Phase 2 / the preview fix.

## 5. Resources

* State: 205,700 components, 441,740 links; `/srv/pandora-oasis/` ≈ 98 MB
  at v0, plus v1's dynamic/graph salience files, claims and snapshots.
* Full state rebuild ≈ 29 s under `modula-agent-run nice -n 10`; claim
  extraction ≈ 66 s the same way; an incremental `next` cycle takes
  seconds and absorbs only new log lines.
* Probe harness (unchanged from v0): load ≈ 1.0 s, ≈ 26 ms/question
  in-process, peak RSS ≈ 416 MB.
* The contested set now reflects the v1 records: 250 components carry
  the contested flag (v0: 664), 10 concepts have reconciliation records
  (v0: 145).

## 6. Verdict

* **Motion: real.** The state now evolves unattended on a schedule,
  incrementally, inside the resource guard, with a log and a snapshot
  per cycle.
* **Retrieval: not improved.** Candidate-set-relative salience — in both
  a dynamic-salience and a link-graph form — does not beat the static
  IDF ordering on the frozen probes (−1/= and −2/−6; abstention perfect
  throughout). Oasis stays out of the live path. The named blocker is
  signal, not machinery: one day of topically-distant query traffic is
  not enough living signal to reorder a library by.
* **Reconciliation: mechanism real, detection still failing.** Claims
  are now genuine assertions (25% fully correct at claim level, with the
  failure modes named and measured), but cross-source conflict records
  are 0/18 because subject attribution and coreference are beyond what
  this extraction can prove. The records ship fenced as UNVERIFIED
  candidates with their measured precision beside them — a detector
  whose limits are known, which is the honest version of the v0 lesson.
* **Boundaries: implemented and verified in the running system.**
  The scheduled cycle learns from aggregate retrieval counts only
  (fields: `ep`/`hits`, `kind`/`count`/`surface`; query text and client
  ip never deserialised), retains no user or session identifier,
  suppresses every signal bucket below **25** events (at the purge:
  2 buckets / 9 events suppressed, counted as numbers only), and the
  text-derived demand state it inherited was purged (102,799 entries).
  The cost is measured, not hidden: the compliant signal set scores
  lower (21/32, 43/56) than the text-derived one did. Training
  separation is physical: no code path from Oasis into training, and
  no training consumer of Oasis state.
