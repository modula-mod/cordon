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

## Abstention semantics

`count: 0` is an explicit empty result: the correct client behaviour is to
abstain, never to guess. The client (`pandora_ask`) returns kind `"none"`
and the V1 wrapper returns an empty-route turn, so the assistant falls
through exactly as if Pandora did not exist. The same happens on any
transport failure (service down, non-200, malformed body): all client
calls return `""` / `"none"`.

Measured caveat (2026-12-29): passage search currently returns low-score
lexical hits for almost any query whose words occur anywhere in the
corpus, so out-of-corpus questions rarely produce `count: 0`. On the
probe set below, abstention correctness was 0/8 for this reason — the
service returned hits (scores as low as 27) for topics that are absent
from every source. Abstention for absent topics therefore needs a
service-side score threshold; the client follows the contract as
specified and does not invent one.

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

Measured live (service up, 2026-12-29):

- Answerable with retry: **22/32** (atoms 16/16, passages 6/16)
- Answerable pass-1 only: **22/32** (retry passes added no wins)
- Abstention correct: **0/8** (see the caveat above: the service
  returns low-score hits for absent topics instead of `count: 0`)

Passage misses are ranking misses: the expected chunk exists in the
corpus but is not in the service's top-5 for the question's terms.

## Query log

The service logs queries locally to
`/srv/pandora-db/logs/queries.jsonl` (preview traffic only). That log is
the growth path for the database: real questions that miss — especially
abstention failures and ranking misses from the probe set — are the
evidence for what to add or re-rank next.
