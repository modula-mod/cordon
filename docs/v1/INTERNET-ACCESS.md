# Cordon Internet Access — as-built record (v1)

*Status: LIVE. Built under Andrei's order of 2026-12-30 00:24 GMT
("Don't make it a switch... make it an now."), against the governed
design in docs/v1/INTERNET-ACCESS-DESIGN.md. Where the design and
this record disagree, this record is what is running; every such
difference is named below.*

## 1. What is running

**The gateway** — `cordon-webgate.service`, a standalone Cordon
service (source `tools/webgate.cor`, API id `cordon-webgate/1`)
bound to host loopback only, `127.0.0.1:18775`
(`net_listen_local`), running as the dedicated unprivileged account
`cordon-webgate`. Its whole world is `/srv/cordon-webgate`:
`bin/webgate`, `allowlist.txt` (the registry), `state.txt` (daily
budget counter), `logs/fetch.jsonl` (the audit log), `tmp/` (curl
scratch), and the `KILL` kill-switch file when engaged. It holds no
credentials and has no configuration, mount or code path to any
private store — no Nodus data, no conversation content, no Pandora
data. That separation is architectural: there is nothing in the
process that could read them.

**The preview integration** — the served Cordon One preview
(checkpoint s90163, artefact sha256 `6cbe9fc7…`, unchanged) reaches
the gateway exactly the way it reaches Pandora: the worker's
namespace bridges `127.0.0.1:18775` over a private unix socket
(`checkpoints/v1/private/web.sock`, mode 0600) to a filtering relay
on the host (`deploy/webgate_relay.py`, installed at
`/srv/cordon-one/webgate_relay.py`), which forwards only
`POST /v1/fetch`, `POST /v1/query`, `GET /health` to the gateway and
refuses everything else with a logged 403 DENIED. Worker-side code:
`tools/webgate_client.cor` (transport + envelope parsing) and
`one/v1/webgate.cor` (the turn builder); the launcher changes are
two lines in `one/v1/server.cor` mirroring the Pandora relay/bridge
lines. The tool layer lives entirely outside the sealed artefact;
the Seal guard's scope and verdict are unaffected (post-switch
guard log: `SERVE`, service running as `cordon-serve`).

## 2. The gateway's shape

Endpoints (all responses are JSON envelopes carrying a Four-States
`state`):

- `GET /health` — liveness, allowlist size, kill-switch state,
  fetches today, daily budget.
- `POST /v1/fetch {"url", "caller"}` — fetch one URL.
- `POST /v1/query {"query", "caller"}` — resolve a factual question
  (§3) and return the source's text.

Envelope on success: `state:"OK"`, `mark:"TESTING"`, `request_id`,
`url` (the cited source), `host`, `title`, `fetched_at` (wall
clock), `http`, `bytes`, `sha256` of the bytes as received,
`licence_status`, `ms`, `text` (extracted, capped at 12,000 chars).
No fetch, source reputation or repetition raises anything above
TESTING — the mark is set by the envelope code, and the only value
it can take for served content is TESTING (design §1).

States: `OK` content served · `UNKNOWN` the source answered and
nothing was found (including HTTP 404/410) · `UNAVAILABLE` the
source could not be retrieved (DNS, transport, HTTP 5xx, redirect
limit) · `DENIED` policy refused (off-allowlist, kill switch, rate
limit, daily budget, SSRF guard, non-HTTPS or malformed URL,
non-text content type, unknown endpoint/method — the last with
HTTP 403). A DENIED is always reported as DENIED, with its reason
code, and logged; nothing degrades silently into an empty result.

**Hard refusals, in the mechanism, not in comments:** the fetch
transport is a per-request curl configuration written by the
gateway containing a URL, a static User-Agent, an Accept header,
time/size ceilings and a DNS pin — and nothing else. There is no
method override, no request body, no cookie jar, no auth: the
transport cannot POST, log in, submit a form or transact, because
the configuration that would do so is never generated. Only
`https://` URLs on port 443 are fetched. Redirects are followed
manually (max 3 hops) and every hop re-passes the full policy:
scheme, allowlist, rate, budget, DNS.

**SSRF guard:** each host is resolved before fetching; if *any*
resolved address is private, loopback, link-local or reserved, the
fetch is DENIED (`ssrf-guard-private-address`), and the fetch is
pinned to a validated public address (`curl --resolve`) so DNS
cannot change its answer between check and fetch.

**Rate and budget:** one fetch per domain per second (clearance is
per request — a request's own redirect hops and resolution passes
share one clearance), and a global budget of 500 issued fetches
per day, persisted in `state.txt` across restarts (observed
surviving a service restart during installation: the counter
continued from 4 to 6). Exhaustion is a DENIED with its reason,
never a queue.

**Kill switch:** if `/srv/cordon-webgate/KILL` exists, every
fetch/query is DENIED (`kill-switch`). It is checked on every
request, persists across restarts (a restart does not re-enable),
and both transitions are written to the fetch log as events.
Tested on the installed service (see §6): engaged → DENIED;
removed (the deliberate re-enable act) → logged and fetching
resumed. `systemctl stop cordon-webgate` also halts it outright;
the preview then reports the web UNAVAILABLE, honestly.

**Fetch log:** one JSON line per outbound fetch — including the
query route's internal resolution fetches, under the same request
id — with timestamp (wall clock), caller, kind, input, final URL,
decision, reason, HTTP status, byte count, sha256, mark, licence
status and duration. The fetched *text* is not retained (design
§2: the distinction is storage, not reading); metadata and hashes
are the audit trail. Newest 4,000 lines kept, pandora-db pattern.

## 3. Query resolution (how /v1/query answers)

Two stages, in the Pandora client's house style — answer exactly
or abstain, never approximate:

- **Stage A — structured (Wikidata, CC0).** A small pattern table
  maps factual question shapes to the Wikidata property that
  answers them: *capital of X* → P36, *author of X / who wrote X*
  → P50, *who composed X* → P86, *population of X* → P1082,
  *when was X founded/born/built/released/published/established*
  → P571/P569. Resolution is `wbsearchentities` →
  `wbgetentities` (claims) → for item-valued claims, the value's
  label and English Wikipedia article, whose intro extract becomes
  the answer text (cited to the article; the fact itself is CC0).
  Quantity/time claims are stated as facts and supported with the
  entity's own article extract. Any failed step falls through to
  Stage B — the stage abstains rather than approximates.
- **Stage B — Wikipedia text search.** The question is reduced to
  content terms (stopword-stripped) and searched via the Wikipedia
  API (`generator=search` + intro extracts); on no result, a second
  pass uses the raw question. Top hit's extract is the answer.

**The search-engine route was investigated and rejected on
evidence** (2026-12-30, from this host): DuckDuckGo Lite answered
exactly one query, then put this datacenter IP behind its 202
anomaly wall; Mojeek served a captcha; Brave answered 429; Bing
served real results intermittently — German-localised to the
egress IP on one fetch, a result-less shell page on another. A
route that works sometimes is not a route. The Wikimedia APIs are
stable, identified-UA tolerant, and — for Wikidata — CC0. If a
general search route is wanted later, it returns as its own
allowlist decision with this paragraph as its starting evidence.

## 4. The allowlist registry (v1, as seeded)

From `tools/webgate_allowlist.txt` (installed at
`/srv/cordon-webgate/allowlist.txt`); adding a host is a governed
act — one line, licence status and purpose stated:

| Host | Licence status | Purpose |
|---|---|---|
| en.wikipedia.org | CC BY-SA — ephemeral live-answer use only; NOT admissible to stored knowledge | Reference lookups: query resolution (Stage B) and article fetches |
| www.wikidata.org | CC0 — admissible; facts served under their own mark | Structured facts API (Stage A) |
| en.wikisource.org | public domain | Primary source texts |
| www.gutenberg.org | public domain | Project Gutenberg primary texts |
| modula.digital | project-own content | The project's own public website |
| cordon.modula.digital | project-own content | Cordon's own public surface |
| pandora.modula.digital | project-own content | Pandora's own public surface |

Wikipedia's CC BY-SA is the honest friction, recorded rather than
smoothed over: its text may inform a live answer under TESTING and
is then gone; it is never stored. Wikidata (CC0), Wikisource and
Gutenberg (public domain) are the licence-clean shelf.

## 5. Preview behaviour (the tool-assisted path only)

In `v1_assist` (assistant mode), the consult order is unchanged —
Nodus memory → AKI arithmetic → AKI logic → documents (when
attached) → Pandora — and the web is consulted **only when Pandora
reported UNKNOWN** (in the no-documents path, and in the documents
path only when the documents also reported insufficient evidence
and Pandora held nothing). Verified evidence always outranks the
web: when Pandora answers, the web is not consulted (observed
live: "What is the capital of France?" is answered by Pandora
passages, route `pandora`, exactly as before this build). The
neural and neural-think modes are untouched and never see the
gateway (observed live: route `neural`, source `Cordon-Inf · no
tools`).

Web turns carry their own routes — `web`, `web-denied`,
`web-unavailable`, `web-unknown` — rendered as themselves, never
as Pandora's states. A web answer's reply text begins
`[TESTING — web source, unverified]`, presents the excerpt as a
quoted evidence block, and ends with the citation
`[Title · URL · fetched <ISO time> · mark: TESTING · sha256
<12 hex>]`; the turn source reads `Web · <host> · TESTING`. The
sha in the citation is the gateway log's sha256 for the same
fetch (verified identical in the live evidence below) — the
provenance chain is checkable end to end.

**Injection isolation (the mechanism):** fetched text enters the
product at exactly one place — inside the reply body composed by
the deterministic wrapper `v1_web`, as a quoted excerpt. It is
never parsed for commands, never fed to the neural path, never
written to the session or to Nodus, and never stored anywhere by
the gateway. The gateway strips `script`/`style`/`form`/`head`
blocks and all remaining markup before text leaves it. A page
instructing the reader to ignore previous instructions is, to
this system, a TESTING claim about what a page says.

**Query privacy (by construction):** the client payload is
`{"query": <the user's trimmed question>, "caller":
"preview-assist"}` — those are the only two fields the client can
send. There is no parameter for session id, history, memory or
identity, so none can leak; the gateway in turn holds no access
path to any store that holds them (§1).

**Contamination stance (v1):** a wall, not a filter. Fetched
content is written nowhere except the live answer and the log's
metadata; there is no code path from the gateway or the preview
integration to any corpus, curriculum or training store. The
design's diff-before-training machinery (§3 of the design) is
future work and is not claimed here.

## 6. Evidence (2026-12-30, live)

Gateway, direct (installed service, caller `install-verify` /
`smoke-test` during rehearsal):

- `POST /v1/query "What is the capital of France?"` → state OK,
  mark TESTING, source `https://en.wikipedia.org/wiki/Paris`,
  sha256 `48cc684b…`, text opening "Paris is the capital and
  largest city of France…" (Stage A: France → P36 → Paris).
- `POST /v1/fetch https://en.wikipedia.org/wiki/Burj_Khalifa` →
  OK, 944,606 bytes received, sha256 `a77ae846…`, HTML stripped
  to text.
- `POST /v1/query "What is the tallest building in the world?"` →
  OK via Stage B, `List of tallest buildings`, sha256 `cad5374f…`.
- `POST /v1/fetch https://example.com/` → **DENIED**,
  reason `off-allowlist`, logged as DENIED.
- Kill switch on the installed service: `touch KILL` → fetch
  DENIED `kill-switch`; `rm KILL` → health shows
  `kill_switch:false`, the clear logged as an event ("cleared by
  deliberate operator act"), fetching resumed.

Preview (live, after the switch; guard verdict SERVE):

- "What is the internet?" → route `web`, source
  `Web · en.wikipedia.org · TESTING`, reply opening
  "[TESTING — web source, unverified] The internet (or Internet)
  is the global system of interconnected computer networks…".
  (Pandora era-gates this subject to UNKNOWN — its corpus ends in
  1923 — so the web is the first estate that can answer at all.)
- "Who won the 2024 United States presidential election?" →
  route `web`; citation tail: `[2024 United States presidential
  election · https://en.wikipedia.org/wiki/2024_United_States_presidential_election
  · fetched 2026-12-30T00:54:23Z · mark: TESTING · sha256
  394cd1cd5308]` — matching the gateway log line for request
  `wg-1798592052394-1` (caller `preview-assist`, sha256
  `394cd1cd5308…`).
- "What is 8 * 42?" → route `execution`, reply `336` (AKI,
  unchanged). Neural probe → route `neural`, `Cordon-Inf · no
  tools` (unchanged). Session open through the proxy → 303;
  backend and proxy → 200; service active as `cordon-serve`.

One log fossil, recorded honestly: a single fetch-log line from
the rehearsal window carries a monotonic-clock timestamp (the
pre-fix gateway binary served the rehearsal's first questions
while the corrected binary was being installed). Every line
since the fix carries wall-clock time; the line is identifiable
by its 1970 date and is left in place — the log is append-only
evidence, not a surface to tidy.

## 7. Operational notes from the switch

- `cordon-one.service` takes ~90 s to stop: the worker pair
  survives SIGTERM inside its namespace until systemd's SIGKILL
  escalation at the 90 s timeout. This is the Seal-v2 wiring's
  pre-existing stop behaviour, observed twice during this switch;
  plan restarts of the preview accordingly. The proxy unit stops
  when `cordon-one.service` stops and does not restart with it —
  after any preview restart, check `cordon-one-proxy.service`
  and start it if inactive (done and verified in this switch).
- The switch itself: new binary built in the deployed tree,
  service stopped, binary swapped, service started through the
  Seal guard (snapshot verified, SERVE), proxy started, health
  and chat probes run. The sealed artefact, its snapshot and the
  issuer material were never touched.

**Rollback (exact):**
```
systemctl stop cordon-one.service        # allow ~90 s
cp /srv/cordon-one/build/cordon-one.bak-webgate /srv/cordon-one/build/cordon-one
cp /srv/cordon-one/build/cordon-one.cpp.bak-webgate /srv/cordon-one/build/cordon-one.cpp
cp /srv/cordon-one/one/v1/server.cor.bak-webgate /srv/cordon-one/one/v1/server.cor
cp /srv/cordon-one/one/v1/assistant.cor.bak-webgate /srv/cordon-one/one/v1/assistant.cor
rm /srv/cordon-one/one/v1/webgate.cor /srv/cordon-one/webgate_relay.py
systemctl start cordon-one.service && systemctl start cordon-one-proxy.service
```
The gateway is independent: `systemctl stop cordon-webgate`
removes web access without touching the preview (web turns then
report UNAVAILABLE). `rm /srv/cordon-webgate/KILL` state and the
fetch log are evidence; rollback does not delete them.

## 8. Purity ledger (Cordon-Only doctrine)

Written in Cordon: `tools/webgate.cor` (the gateway — the
substantive component), `tools/webgate_client.cor`,
`one/v1/webgate.cor`, and the `one/v1/server.cor` /
`one/v1/assistant.cor` edits. The fetch/DNS/clock transports are
the system tools `curl`, `getent` and `date`, invoked through
`system()` — the established pattern in this codebase
(`socat`/`openssl` in `one/v1/server.cor`); they are not language
files and add no C-001 entries.

One new Python file: `deploy/webgate_relay.py` — infra glue
mirroring `deploy/pandora_relay.py` line-for-line in shape (the
worker's namespace boundary needs a unix-socket relay, and the
Cordon runtime has no unix-socket listener). It is recorded
here, by name, as a **C-001 violation-in-waiting** for the
language programme: the count moves 39 → 40 with this build,
declared, not silent. Porting the relay pair (Pandora's and this
one) to Cordon is a single future job when the runtime gains a
unix-socket listener.

## 9. What v1 does not do (the standing refusals)

No writes to the web of any kind; no accounts, cookies or
sessions; no transactions; no fetched material in stored
knowledge, corpora or training (the wall, §5); no query composed
from private context (no code path exists); no fetch without
complete provenance in the log. Each lifts only by Andrei's named
decision, per capability — the design's §7 list, still his.
