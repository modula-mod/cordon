# Evidence Surface — marks on the glass, by default

*Built 2026-12-30 (Andrei's approval of Matei's proposal, 00:27 GMT).
The preview at cordon.modula.digital now shows the epistemic mark of
every answer in the normal chat surface — not in a debug mode, not on
request. What the scoreboard does for the programme, the answer page
now does for every single answer.*

## What the user sees

- Every answer opens with a small inline chip: the Bleed mark
  (**PROVEN** / **TESTING** / **UNKNOWN** / **CONTRADICTED** — the exact
  vocabulary, no synonyms) plus a quiet source-kind label
  (*Pandora*, *AKI execution*, *Local source*, *Web*, *Model only*,
  *Nodus session*, *No evidence*).
- Multi-claim evidence answers carry the mark per claim block:
  each Pandora atom sense and each attached-source excerpt is marked
  individually.
- Under each answer, an **Evidence** detail (one click/tap) holds what
  used to be dumped into the flow: the mark, the route and status, and
  the citation or reproduction reference — Pandora **atom IDs**
  (e.g. `w1913:972045:zephyr`) or passage source/chunk IDs, the AKI
  **execution trace** (the evaluated expression plus a deterministic
  trace id), or the attached source's line + SHA-256 reference.
- The JSON API (`/api/chat`, `/v1/chat`) carries the same surface as
  data: `evidence_mark`, `evidence_kind`, `evidence_detail`.
- Neural answers stream with a **TESTING · Model only** chip in front
  of the generated text — the mark arrives before the words, not after.

## How a mark is earned (presentation-layer classification)

| Turn | Mark | Why |
|---|---|---|
| Pandora atom / passage, status `source excerpt` | PROVEN | Citation-backed; atom/chunk IDs in the detail |
| Attached-source retrieval, status `source excerpt` | PROVEN | Direct excerpt with document line + SHA-256 reference |
| AKI execution: `integer calculation`, `output matched`, `derived` | PROVEN | The result was executed/derived, trace in the detail |
| Web route (gateway envelope, when it lands) | TESTING | Web-derived text enters as TESTING, promoted only via verification |
| Neural / neural-think (`unverified`), memory, guide, session text | TESTING | Model/session text is TESTING at best — no unearned marks |
| `insufficient evidence`, `abstained`, `unknown`, `unsupported`, `rejected` | UNKNOWN | Abstention stated plainly |
| Pandora UNAVAILABLE | UNKNOWN mark, with the detail and route label preserving **UNAVAILABLE** as its own state (Four-States Doctrine) | An outage is not a lack of evidence, and the surface says both |
| Explicit contradiction status/route | CONTRADICTED | First-class, per Bleed v1 |

## Two rulings the surface obeys

- **Provenance ≠ correctness** (Andrei, 2026-12-30 00:28): a Pandora
  citation proves what a source *says*, not that the source is right.
  Every Pandora evidence detail states this in plain words.
- **The compiler proves validity, not correctness**: the execution
  mark rests on the AKI execution itself (the expression was evaluated
  / the program ran in isolation and its output matched), and the
  detail shows the trace so the claim can be re-derived.

## Boundaries kept

- The sealed artefact is untouched: `model.cinf` sha256
  `6cbe9fc7…` before and after; the Seal guard returned **SERVE**
  (verify-snapshot, engine exit 0) on the restart that deployed this.
- The change lives in the answer presentation layer only:
  `one/v1/view.cor` (marks, chips, evidence detail, CSS),
  `one/v1/server.cor` (marked rendering in the live page path; the
  neural TESTING chip), `one/v1/http.cor` (JSON evidence fields),
  `one/v1/pandora.cor` + `tools/pandora_client.cor` (atom/chunk IDs
  carried into the turn source), `one/v1/tools.cor` (execution trace
  IDs). No state-format change: existing sessions restore unchanged.
- Pandora data untouched; no contention with training bursts
  (builds ran under `modula-agent-run`, niced).

## Verification (live, 2026-12-30 00:37 GMT)

- Service active; guard SERVE; backend 18771 and proxy 18772
  listening; proxy `/login` 200; public HTTPS without Basic Auth 401
  (outer gate intact).
- Fresh session through the proxy: session open 303.
- *"What is a zephyr?"* → **PROVEN · Pandora** inline; detail cites
  atom `w1913:972045:zephyr` with the provenance note.
  (`docs/v1/evidence/evidence-surface-pandora.html`)
- *"Calculate (136 + 24) * 3"* → **PROVEN · AKI execution**, answer
  480, trace `((136 + 24) * 3) · trace a539b2f510c7410d`.
  (`docs/v1/evidence/evidence-surface-execution.html`)
- *"What is my favourite colour?"* → **UNKNOWN** chip, plain
  abstention, detail naming the checked source.
  (`docs/v1/evidence/evidence-surface-unknown.html`)
- API JSON for the zephyr question carries `evidence_mark: PROVEN`
  and the full detail. (`docs/v1/evidence/evidence-surface-api.json`)
- Product suite: `tests/v1_product.cor` — PRODUCT_PASS
  (26 turns, 2 reloads, 0 unintended mutations).

## Rollback (one step)

Pre-change copies live on the preview host:
`/srv/cordon-one/one/v1/.bak-evidence-surface/` (the six source files)
and `/srv/cordon-one/build/cordon-one.bak-evidence-surface` (the
previous binary). Restore the binary (and sources, if the tree must
match), `systemctl restart cordon-one.service` — the guard re-verifies
and serves the same sealed artefact either way.
