# Pandora DB API

Pandora DB is a read-only, loopback-only knowledge service for Cordon One.
It serves dictionary atoms (Webster's Revised Unabridged Dictionary, 1913)
and passage chunks from the library v2 corpus. It never writes memory and
has no write endpoints.

- Base: `http://127.0.0.1:18773`
- API id: `pandora-db/1`
- Client: `tools/pandora_client.cor` (self-contained, no V1 types)
- V1 route: `one/v1/pandora.cor`, route label `pandora`
  (displayed as `retrieval · Pandora`)

## The Four-States Doctrine

> **UNKNOWN, UNVERIFIED, UNAVAILABLE and DENIED are four different states.
> Never confuse them with one another.**

This doctrine (Andrei, 2026-12-29) is a standard across Cordon, AKI and
Moliboo. Applied to this contract:

- **UNKNOWN** — no evidence found. The service answered and there was
  nothing there. Expressed as a successful response with `count: 0` and
  `hits: []`. An abstention is UNKNOWN; it is never an error.
- **UNVERIFIED** — evidence exists but is not proven. Derived /
  enhancement-layer data is UNVERIFIED until its admission gates pass
  (the enhancement pipeline in `tools/pandora_enhance.py` records a
  `gates` field on every derived artefact and admits only artefacts
  marked `abcd-pass`); unverified data must not be presented or served
  as established evidence.
- **UNAVAILABLE** — the service/source could not be reached. Expressed
  as a distinct error response, NEVER serialised as `count: 0`: on the
  public surface this is HTTP 503 with `state: "UNAVAILABLE"` and no
  `count` field (see docs/PANDORA-PUBLIC.md). A client that cannot reach
  this service reports UNAVAILABLE, not an empty answer.
- **DENIED** — policy or permission refused. Rate-limit, method and
  auth refusals are DENIED (on the public surface: HTTP 429 / 405 /
  404 with `state: "DENIED"`). This service itself is read-only and has
  no write endpoints to deny; the public proxy expresses DENIED for the
  refusals it enforces.

How a successful answer expresses state: a `/v1/search` or `/v1/atom`
response with `count > 0` is evidence found — the state is implicit in
the hits on this internal service, and the public proxy makes it
explicit with `"state": "OK"` (and `"state": "UNKNOWN"` on a
`count: 0` response). Clients must branch on the state, not merely on
`count`: UNKNOWN means abstain; UNAVAILABLE means retry later, not
abstain-as-if-empty; DENIED means stop and respect the refusal;
UNVERIFIED means do not cite it as proven.

## Endpoints

### GET /health

Liveness and corpus size. Real response (measured 2026-12-29):

```json
{"api":"pandora-db/1","status":"ok","atoms":102751,"concepts":82651,"chunks":102265,"terms":94655,"sources":105}
```

### POST /v1/atom

Request: `{"term":"quagmire"}`

Response shape:

```json
{"type":"atom","term":"quagmire","count":K,
 "hits":[{"atom":"...","concept":"quagmire","pos":"n.",
           "meaning":"Soft, wet, miry land, which shakes or yields under the feet. ...",
           "source":"websters-1913","source_title":"...","era":"1913",
           "loc":"...","synonyms":["morass","marsh","bog","swamp","fen","slough"]}]}
```

One hit per sense, in dictionary order. `synonyms` may be absent or empty.

### POST /v1/search

Request: `{"query":"constitution aim form","limit":5}`

Response shape (real excerpt, 2026-12-29):

```json
{"api":"pandora-db/1","type":"search","query":"constitution aim form","count":5,
 "hits":[{"chunk":"pg815:16529","ord":16529,"source":"pg815",
           "title":"Democracy in America, Vol. 1 (Tocqueville)","domain":"law",
           "era":"19th c.","score":78,"off":833770,"text":"form than to the substance ..."}]}
```

Hits are ranked by the service's lexical score, best first. `chunk` is
`<source id>:<ordinal>`; `off` is the byte offset in the source text.
`count` is the number of hits actually returned in `hits`
(`count == len(hits) <= limit`); it is not a total-match count.

Scoring (service-side, since 2026-12-29): each term has an IDF weight
computed at load, `w(term) = round(100 * ln(1 + N/df))`, where
`N = 102265` chunks and `df` is the term's postings count. A chunk's
score is `sum over distinct matched terms of w(term) * min(freq, 2)
+ 10 * (distinct matched terms)`, ranked descending with ties broken
by the lower chunk ordinal. The freq cap of 2 (lowered from an initial
8 during tuning) makes term coverage dominate raw repetition.

## Abstention semantics

`count: 0` is an explicit empty result — state **UNKNOWN** under the
Four-States Doctrine above: the correct client behaviour is to abstain,
never to guess. The client (`pandora_ask`) returns kind `"none"` with
`state: "UNKNOWN"`. The V1 wrapper renders it as a routed
`pandora-unknown` turn (status `unknown`, UI label
`knowledge · unknown`): the state is named, never disguised as a
service failure. With documents attached, a document answer still
takes precedence over both Pandora no-evidence states (UNKNOWN and
UNAVAILABLE): only Pandora evidence overrides the docs answer, so a
docs question renders the docs outcome, never a Pandora state.

A transport failure is a different state, **UNAVAILABLE** — it is no
longer folded into the same result as an empty answer. Since
2026-12-29 the client separates them: a connection failure, non-200
status or malformed body yields kind `"none"` with
`state: "UNAVAILABLE"` (the low-level raw calls still return `""`,
but the parsed calls and `pandora_ask` preserve the distinction in the
result's `state` field). The V1 wrapper checks `state`: UNAVAILABLE
becomes a routed `pandora-unavailable` turn (status `unavailable`,
UI label `knowledge · unavailable`), so an outage is visible as an
outage — "nothing there" (UNKNOWN — abstain) is never rendered as
"could not reach it" (UNAVAILABLE — retry later), or vice versa.

Abstention rule (service-side, final tuning 2026-12-29): a hit is
returned only if it matched **≥ 2 distinct query terms AND at least
one of them is discriminative (df ≤ 1023, ~1% of chunks)**. If no hit
satisfies the rule, the search returns `count: 0` / `hits: []`. The
client follows the contract as specified and does not invent its own
threshold.

Measured iteration history on the probe set below (service-side rule
changes only; the probe set was not edited):

- Pre-fix (score = sum(freq) + 25·distinct, no abstention rule):
  answerable 22/32 (atoms 16/16, passages 6/16), abstain 0/8 — the
  service returned hits with scores as low as 27 for absent topics.
- Iteration 1 (IDF scoring, freq cap 8, abstention gated on the top
  hit passing "≥2 distinct OR one df ≤ 1023 term", per-hit filter for
  the rest): answerable 21/32 (passages 5/16), abstain 0/8. The
  top-hit veto killed answerable queries whose top hit was a single
  common term.
- Iteration 2 (per-hit filter only, same "OR" rule): answerable
  21/32 (passages 5/16), abstain 0/8. Absent-topic queries still
  matched single rare terms (e.g. `password`, df 10) or pairs of
  common terms.
- Iteration 3, final (freq cap 2; rule strengthened to "≥2 distinct
  AND ≥1 discriminative term"): answerable **23/32** (atoms 16/16,
  passages 7/16), abstain **3/8**.

Remaining failures are honest limits of lexical matching on this
corpus, not contract violations: several expected passage chunks
share only one query term with their question (e.g. the Paine
"necessary evil" chunk matches only `government`), and several
"absent" topics have period senses in a pre-1923 corpus
(`apollo` + `moon` in mythology/astronomy, `double` + `helix` in
geometry, `first` + `computer` in Babbage-era texts), so they
legitimately satisfy the rule.

## Preview relay (Cordon One workspace)

The preview worker runs inside a loopback-only network namespace, so
it cannot reach the service's host loopback directly. It reaches
Pandora through a dedicated relay with the same shape as the
preview's own 18771 relay, in reverse: a socat bridge inside the
namespace listens on 127.0.0.1:18773 and forwards over a private
unix socket (`checkpoints/v1/private/pandora.sock`, mode 0600) to
`deploy/pandora_relay.py` on the host.

The relay is read-only and narrowly scoped:

- It forwards ONLY `POST /v1/atom`, `POST /v1/search` and
  `GET /health`, verbatim, to the Pandora service at
  127.0.0.1:18773 — the only host address it can reach at all.
- Any other method/path is refused with HTTP 403 and logged as a
  policy DENIED at the relay. (The V1 client only ever issues the
  three query endpoints, so a refusal never masquerades as a
  knowledge state; the service itself has no write endpoints.)
- If the service is down, the relay answers 502, which the client
  correctly reports as UNAVAILABLE — never as a `count: 0` UNKNOWN.
- The relay adds no public surface: the unix socket lives in the
  preview's private directory, and the service stays bound to host
  loopback only.

## Provenance and era labels

Every hit carries its provenance: atom hits carry `source`
(`websters-1913`), `source_title`, `era` (`1913`) and `concept`; passage
hits carry `source` (e.g. `pg815`), `title`, `domain`, `era`
(e.g. `18th c.`, `19th c.`, `ancient (trans. 19th c.)`) and `chunk`.

Era labels matter: the corpus spans ancient to early-20th-century texts.
Historical sources are historical knowledge, not modern authority.

V1 presentation rules (`one/v1/pandora.cor`):

- Atom hits: every sense listed, numbered, each ending with the citation
  `[Webster's Revised Unabridged Dictionary · 1913 · <concept>]`, plus a
  `Synonyms: ...` line when any sense carries synonyms. Turn status
  `source excerpt`, source `websters-1913 · Pandora`.
- Passage hits: excerpts in rank order, each suffixed
  `[<Title> · <era> · <chunk id>]`. When hits span ≥ 2 distinct sources,
  the reply is prefixed `From N sources in Pandora:` with the source
  titles. When those sources carry ≥ 2 distinct era labels, it adds:
  "These sources are from different eras (<era1>; <era2>) and may reflect
  the knowledge of their time; they are shown together, not merged."
  Turn status `source excerpt`, source `Pandora · <source ids>`.

## Query understanding and retry rules

Implemented in `pandora_ask` (`tools/pandora_client.cor`):

- Terms: lowercase word split; stopwords mirror the `v1_terms` ignore
  list in `one/v1/retrieve.cor`, extended with `define`, `meaning`,
  `means`, `called`.
- Definition intent — patterns `what is a/an/the X`, `what are X`,
  `define X`, `meaning of X`, `what does X mean` — is the ONLY path to
  atom lookup (strict rule). Pass 1: atom lookup on X. If the atom count
  is 0, pass 2: passage search with X's terms.
- General questions never touch the atom path. Pass 1: passage search
  with all content terms joined. Pass 2 (only if pass 1 returned 0):
  reduced terms — the first two content terms, or the single longest
  term when there are fewer. Pass 3 (only if still 0 and ≥ 3 terms):
  the single longest term.
- The result records `pass_used` (the pass that produced the hits),
  `attempts`, and `query_used`.

Assistant wiring (`one/v1/assistant.cor`, assistant mode only): Pandora
is tried after memory/math/logic. If the session has documents, the docs
lookup runs first and Pandora is tried only when it reports
`insufficient evidence`; a routed Pandora turn wins, an unrouted one
leaves the docs result unchanged. Without documents, Pandora is tried
before the final abstention. Retrieval mode stays docs-only.

## Probe coverage

Probe set: `tests/pandora/probes.txt` (40 probes: 16 Webster atom
questions, 16 library-passage questions, 8 abstentions). Every expected
substring was verified by grepping the staging corpus
(`/srv/pandora-db/staging/atoms.txt` resp. the named `pg*.txt`).
Runner: `tools/pandora_probe.cor`
(`cordon build tools/pandora_client.cor tools/pandora_probe.cor`, then
run it with the probes path). Matching is case-insensitive with
whitespace collapsed, because the library texts are line-wrapped.

Overlap check (2026-12-29): no probe question and no expected substring
occurs in `datasets/eval/heldout.txt` or `datasets/eval/audit.txt`
(0/40 and 0/32 — one initial probe, expected substring `ventilation`,
was replaced after it matched heldout). Against the training corpus
`/root/cordon-data/real-library.txt`, 0/40 questions and 10/32 expected
substrings occur (the library books overlap the training library; this
is reported, not disqualifying — the disqualifying check is the frozen
eval corpora above).

Measured live (fixed service, 2026-12-29, after the IDF +
abstention-rule fix; see the iteration history under
"Abstention semantics"):

- Answerable with retry: **23/32** (atoms 16/16, passages 7/16)
- Answerable pass-1 only: **23/32** (retry passes added no wins)
- Abstention correct: **3/8** (probes 33, 36, 40 now return
  `count: 0` on every pass)

Passage misses are ranking/coverage misses: the expected chunk
exists in the corpus but is not in the service's returned top-5 for
the question's terms — in several cases it shares only one query
term with the question.

## Query log

The service logs queries locally to
`/srv/pandora-db/logs/queries.jsonl` (preview traffic only). That log is
the growth path for the database: real questions that miss — especially
abstention failures and ranking misses from the probe set — are the
evidence for what to add or re-rank next.

## Live update log

The database grows by addition, without retraining or service code
changes (full record: docs/PANDORA-DB-CHANGELOG.md and
/srv/pandora-db/CHANGELOG.md on the host).

- 2026-12-29: + Meditations (Marcus Aurelius, Long trans., PG #2680,
  public domain) via the documented update path. Live stats after the
  addition: 106 sources, 102,731 chunks, 94,813 terms, 8,645,298
  postings; atoms unchanged (102,751). Coverage re-measured on the
  fixed probe set after the addition: answerable 23/32, abstain 3/8 —
  unchanged. The /health and /v1/stats examples above predate the
  addition (105 sources) and are kept as the v1 build record.
