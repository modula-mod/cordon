# Pandora DB — failure analysis (Phase 2, Workstream A)

Date: 2026-12-29. Sources of evidence: the live query log
`/srv/pandora-db/logs/queries.jsonl`, the frozen v1 probe set
(`tests/pandora/probes.txt`, 40 probes) and the new v2 probe set
(`tests/pandora/probes-v2.txt`, 80 probes), both run the same day against
the live service (`pandora-db/1`, 106 sources, 102,731 chunks) with
`tools/pandora_probe.cor`. Full per-probe results:
`tests/pandora/results-v1-baseline.txt`, `tests/pandora/results-v2-baseline.txt`.

State discipline (doctrine, 2026-12-29): UNKNOWN (service answered empty),
UNVERIFIED (evidence exists, unproven), UNAVAILABLE (service unreachable),
DENIED (policy refused) are different states. In both probe runs
UNAVAILABLE = 0 (health OK before/after, no transport failures, no
`PANDORA_UNAVAILABLE` marker): every abstention PASS is a genuine UNKNOWN,
and no miss below is an outage artefact. DENIED does not occur in this
read-only service.

## Baselines (measured live, 2026-12-29)

- v1 (frozen): answerable **23/32** (atoms 16/16, passages 7/16),
  abstain-correct **3/8**. Reproduces the documented v1 numbers exactly.
- v2 (new): answerable **39/56** (passages 22/38, atoms 10/10,
  era-reliability 7/8), pass-1-only 38/56, abstain-correct **7/24**
  (period-sense traps 1/8, anachronism 2/10, era-confusion 4/6).

## Log shape

The log had 793 entries at task start (preview traffic + v1 probe runs);
the v1+v2 baseline runs added ~470 more (1,263 total at analysis time).
Entries: atom and search calls including the client's retry passes, so the
same question appears several times with reduced term sets. `hits` in
early search entries is a raw candidate count (e.g. `captain of the ship`
= 101,069) from before the abstention rule; later entries reflect the
filtered result. 140 entries returned 0 hits (81 search, 59 atom).

## Failure categories

### 1. Ranking / lexical passage misses (largest answerable loss)
The expected chunk exists in the corpus (grep-verified for every v2
probe) but is not in the returned top-5, or shares only one query term
with the question and is filtered by the "≥2 distinct terms + ≥1
discriminative" rule. v1 passages: 9/16 fail; v2 passages: 16/38 fail.
Examples:
- v1 #19 Paine "necessary evil": the chunk matches only `government`
  (documented in PANDORA-DB-API.md).
- Log: `bacon essay studies` returned 0 hits 22 times (the retry passes
  of v1 probe #31) — the Of Studies chunk does not share two content
  terms with the question's reduced forms.
- v2 #1 Gibbon (Constantinople/Mahomet), #8 Burton (Ujiji itinerary
  table chunk), #29 Dickinson ("hope is the thing with feathers"),
  #30 Sonnet 18: all verified present in their source, none surfaced.

### 2. Period-sense false positives (largest abstention loss)
Modern questions whose words have legitimate pre-1923 senses satisfy the
abstention rule and return period hits instead of UNKNOWN. v1: 5/8
abstentions fail this way (`apollo`+`moon`, `double`+`helix`,
`first`+`computer`). v2 period-sense traps: 7/8 fail — email (Gutenberg
front-matter / 1913 "email" = enamel), computer virus (medical `virus`,
`computer` = one who computes), tweet (bird sound), tablet computer,
electric-car charging (`charging` in military/financial senses),
fibre broadband (`internet` occurs in Gutenberg credits), streaming
television. Only "wireless mouse to my laptop" abstained correctly
(`laptop` is wholly absent from the corpus).

### 3. Anachronism false positives
Post-1923 events asked about directly still return hits because their
constituent terms are common period words: v2 8/10 fail — Mars landing
(`mars` + `landed`/`marsh` chunks), World Wide Web, iPhone, United
Nations founded, 1929 crash, Berlin Wall, 1966 World Cup, Titanic wreck
(`titanic` occurs only as the adjective "huge" and in Thoreau's
metaphor — the ship is absent in substance, yet other terms carry the
query over the rule). Penicillin and COVID-19 abstained correctly:
`penicillin` and `covid`/`coronavirus` occur in zero chunks (the log's
39 `fleming` hits are the Flemings of Dante and a Cape Town merchant,
not Alexander Fleming).

### 4. Era-confusion / modernised-reference contamination
2/6 era-confusion probes fail. "Define a jet engine" and the GPS
question return hits: Roget's Thesaurus (pg10681, 1911 ed. as staged)
literally lists "jet engine", "laser" and "television" in its category
lists — modern editorial apparatus inside a period source. A 1913
dictionary correctly abstains on `selfie`, `laser printer`,
`blockchain`, and television broadcasting (no Webster atom for any of
them; `broadcasting`+`television` co-occur in zero chunks).

### 5. Missing coverage (genuine UNKNOWNs — correct behaviour, real gaps)
Zero-hit log queries that are period-plausible but absent from the
106-source corpus: `owns helicopter` (×2; no atom/chunk for the word),
`quantum chromodynamics lattice` (post-period science — correctly
absent), `heart blood body` (anatomy phrasing with no matching chunk).
Correct UNKNOWNs in the log (modern topics rightly empty):
`current price cryptocurrency token` (×11), `double helix structure
dna` (×11), `world war ii end`, `quantum computer store`,
`i reset password smartphone`.

### 6. Era-reliability (evidence exists; era must travel with it)
7/8 v2 era probes retrieved their historical evidence with the correct
source: Nightingale on foul ward air (pg17366), Home Medical Library on
scarlet fever (pg27943), Kingsley's Niger Delta report (pg5891), and
the 1913 Webster senses of evolution ("continuous progress from the
homogeneous to the heterogeneous"), bacterium ("a microscopic vegetable
organism"), aeroplane and automobile. These are correct retrievals of
period evidence — presented without their era label they would read as
modern facts, which is a presentation-layer duty (the V1 wrapper already
suffixes era citations), not a retrieval failure. The one retrieval
failure is the Red Cross wound/iodine probe (#51, pg32250): the chunk
is verified present but did not surface — a category-1 ranking miss.

## Notes on method
- Every v2 answerable expected substring (56/56) was grep-verified in
  the actual chunk texts (`/srv/pandora-db/data/chunks.txt`, normalised
  case/whitespace) restricted to its named source, or in the staged
  Webster atoms for `websters-1913` probes.
- Every v2 abstention (24/24) was substance-checked: constituent concept
  terms were searched for co-occurrence in a single chunk (all sets: 0
  chunks), and known substring artefacts were inspected by hand
  (`iphone` ⊂ "Tisiphone", `titanic` = adjective, `mars`/`landed` in
  "marsh" contexts, Roget's modern list words).
- Overlap check: all 80 v2 questions and all 56 expected substrings
  were searched (normalised) in the frozen eval corpora
  `datasets/eval/heldout.txt` (sha256 1fbc3321…) and
  `datasets/eval/audit.txt` (sha256 410064df…): **0 overlaps**.
  (The word "ventilation" was deliberately avoided as an expected
  substring — it occurs in heldout and already cost v1 a probe.)
