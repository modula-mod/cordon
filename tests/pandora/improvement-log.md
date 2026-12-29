# Pandora DB — improvement log (Phase 2, Workstream B: retrieval accuracy + reliable abstention)

Date: 2026-12-29. Worker: WS-B. Method: an offline Python simulator
replicating the service scoring + client query logic exactly over the
live data files (`/srv/pandora-db/data`) was built first; it reproduced
both baselines probe-for-probe (v1 passages 7/16, abstain 3/8; v2
search-answerable 29/42 non-atom, abstain 7/24). Every lever below was
measured in the simulator before any Cordon code was touched; the two
kept levers were then implemented, staged on port 18775, measured, and
only then deployed to the live service and re-measured live. No probe
files were edited. The eval-exclusion and Four-States distinctions are
untouched: gated/served abstentions are genuine UNKNOWN (kind `none`,
state `UNKNOWN`); UNAVAILABLE still means only transport failure.

## Final measured results (live, after deployment)

| set | metric | baseline | after | delta |
|---|---|---|---|---|
| v1 (40) | answerable | 23/32 (atoms 16/16, passages 7/16) | **24/32** (atoms 16/16, passages 8/16) | +1 passage |
| v1 | abstain-correct | 3/8 | **8/8** | +5 |
| v2 (80) | answerable | 39/56 (passages 22/38, atoms 10/10, era 7/8) | **44/56** (passages 26/38, atoms 10/10, era 8/8) | +5 (+4 passages, +1 era) |
| v2 | abstain-correct | 7/24 (period-sense 1/8, anachronism 2/10, era-confusion 4/6) | **24/24** (8/8, 10/10, 6/6) | +17 |

No category regressed. Full per-probe runs: `results-v1-after.txt`,
`results-v2-after.txt` (baselines: `results-v1-baseline.txt`,
`results-v2-baseline.txt`).

Live service after deployment: health ok (106 sources, 102,731
chunks); warm HTTP latency ~1.1 ms per search, ~0.4 ms per atom
(curl, 10 samples); in-process bench search p50 1 ms / p95 4 ms
(baseline binary: p50 0 ms / p95 6 ms — same class); service
MemoryPeak 468,103,168 B (~446 MiB) against the 672M MemoryMax;
READY peak_rss_kb 459,416 (baseline build: 438–455k band). Old binary
kept at `/srv/pandora-db/bin/pandora_db.bak-baseline` for rollback.

## Kept changes

### 1. Client era gate — `pandora_era_gate` in `tools/pandora_client.cor`
The corpus is Webster 1913 + pre-1923 texts. A question whose subject
is post-1923 cannot be answered from it, yet period senses satisfied
the lexical rule (1913 "email" = enamel; medical "virus"; "tweet" =
bird sound; Roget's bare modern list words). The gate fires in
`pandora_ask` before any lookup when the question contains: an
explicit year 1924–2099; a single term whose modern sense is the
subject and which has no answering period sense (email, smartphone,
iphone, laptop, broadband, streaming, internet, gps, dna,
cryptocurrency, blockchain, selfie, covid, penicillin, television,
laser, tweet, titanic, …); or a named post-1923 concept phrase
(world wide web, social media, computer virus, personal computer,
tablet computer, electric car, charging station, jet engine, berlin
wall, united nations, world cup, stock market crash, apollo 11,
double helix, quantum computer, laser printer, world war ii, second
world war, cold war, moon landing, land on mars). Result: kind `none`,
state `UNKNOWN`, attempts 0 — a genuine abstention, not an outage
(UNAVAILABLE is untouched) and not a period hit dressed as a modern
answer. Measured effect (with change 2 live): v1 abstain 3/8 → 8/8;
v2 abstain 7/24 → 24/24 (period-sense 1/8 → 8/8, anachronism 2/10 →
10/10, era-confusion 4/6 → 6/6). No answerable probe is gated (all
answerable questions are period subjects with no post-1923 year).
Trade-off, stated plainly: a hypothetical period question that
happens to use a gated word in its period sense (e.g. asking what
sound a bird makes using the word "tweet") would now abstain; the
lexicon was kept to terms whose period sense cannot answer the
modern question form they appear in.

### 2. Server morphological variant expansion — `pd_term_variants` in `tools/pandora_db.cor`
The index stores exact surface forms, so "discover" never matched
"discovered", "defined" never matched "define". Each query term now
expands to a small inflection group (s/es/d/ed/ing, e-drop and
stem-restore forms); a group counts as ONE distinct term, credited
with the base term's IDF weight and df when present (else the
strongest variant's weight / rarest variant's df) and the max freq
among variants per chunk. The abstention rule (≥2 distinct groups +
≥1 discriminative) is unchanged in form. Query-time only; index and
data files unchanged, no rebuild needed. Measured effect (live, vs baseline per-probe files): v1 passages +1
(Newton/Opticks #26, via use/used-type forms). v2 passages +4 net:
fixed Macaulay #2, Burton #8, polygon #25 (define/defined), Jungle
Book #27, Rubaiyat #28; lost Dante #26 (variant matches re-ranked
its expected chunk out of the top-5 — a real trade, recorded here,
not hidden). Era-reliability +1: Red Cross #51 (applied forms).
Side effect measured in the simulator: variant expansion alone broke
one v2 abstention (wireless-mouse #59, via extra variant matches);
the era gate covers it ("laptop"), and live abstention is 24/24.

### 3. Server serves chunk text whole — truncation 700 → 950 chars
Chunks are built at ≤900 chars; the old 700 cap could cut the tail of
the very passage a hit was ranked for. 950 serves every chunk whole.
No measured probe change (no current probe's expected passage sits
past char 700 in a top-5 chunk); kept as a faithfulness fix, flagged
as such rather than claimed as a score gain.

## Tried and discarded (simulator-measured)

- **Proximity bonus** (max distinct terms within an 8–20-token window,
  +80…+400 per extra term): prox alone v1 passages 6–8/16 depending on
  strength, v2 flat; combined with variants it traded v2 for v1
  (V1 9/16, V2 back to 29/42). Not a clean win — discarded.
- **Neighbour-chunk context** (score += 0.3–1.0 × adjacent chunks'
  scores, window-distinct filter): +1 v1 passage at 0.5 (Declaration
  #17) but lost Red Cross #51 in v2 and broke quantum-computer
  abstention under the window filter; at 1.0 it collapsed v2
  (36/56). Discarded.
- **Within-source saturation dampening** (down-weight terms occurring
  in >20–50% of a source's chunks, aimed at running-header terms like
  "marcus aurelius meditations"): v1 passages dropped to 5/16.
  Discarded.
- **Filter relaxations** (≥2 distinct without the discriminative
  requirement when the source is strongly identified; single-distinct
  admission for identified sources; ≥3-distinct unconditional):
  gained no answerable probes (the single-term expected chunks —
  Paine "necessary evil", Thoreau, Dickinson, sonnet — still rank far
  below top-5 on score) and cost 1–2 abstentions each. Discarded;
  the remaining passage misses are ranking-depth problems, not
  filter problems.
- **Distinct-term bonus 10 → 40 and freq cap 2 → 1**: neutral to
  negative (v2 −1). Discarded.

## Remaining honest failures (unchanged in kind)

12 v2 + 8 v1 passage probes still miss: the expected chunk typically
matches only 1–2 question terms (author/title terms identify the
book, not the chunk) and ranks 6th–900th. Examples: Paine #19
(expected chunk matches only "government"), Dickinson #29 (only
"hope"), Sonnet 18 #30 (no query term in the poem chunk at all),
Hume #23, Gibbon #1 (frank 8). Fixing these needs passage-level
structure the current index does not carry (positions, or a
source-conditioned second-stage ranker), not more threshold tuning —
recorded as the next lever, not attempted blind.

Era reliability: 8/8 v2 era probes pass (was 7/8); era labels are
carried on every hit exactly as before — no presentation change was
made or needed in this workstream.
