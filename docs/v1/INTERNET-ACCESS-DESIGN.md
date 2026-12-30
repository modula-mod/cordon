# Cordon Internet Access — governed design (v1)

*Status: THE BUILD'S SPECIFICATION. Commissioned as a design by Andrei,
2026-12-30 00:23 ("Also... soon... might need to give Cordon internet
access"); at 00:24 he changed the scope: "Don't make it a switch...
make it an now." The build proceeds against this document. The
governance in it is not advisory — a build that dilutes a section below
is a build that has departed from spec, and the departure is a defect.
Decisions listed in §7 that remain Andrei's are flagged there; the
build does not pre-empt them.

## 0. The principle the design serves

The internet is the largest unverified corpus in existence. Every other
knowledge source Cordon touches earned its place through a pipeline —
Pandora's sources were selected, licensed, hashed and verified; the
training corpora are licence-clean and frozen; the evaluation
instruments are sealed. Internet access must enter that world as a
**witness under examination**, never as an authority with a key to the
building. Every section below is that principle made mechanical.

## 1. Epistemic status of the open web

- **Everything fetched enters as UNKNOWN.** On decomposition into
  claims (Bleed's machinery), a fetched claim's ceiling at fetch time
  is **TESTING** — present, citable, unproven. No fetch, no source
  reputation, no repetition across sites raises a claim above TESTING
  by itself. The web's agreement with itself is not verification;
  syndication and scraping make a thousand pages one witness repeated.
- **Promotion to PROVEN happens only through the existing earning
  paths**, unchanged: AKI execution for what can be executed; Bleed
  reproduction against preserved evidence for what can be re-derived;
  Pandora's source-verification pipeline for what is admitted to stored
  knowledge (§2). A fetched claim that cannot travel one of those paths
  stays TESTING forever, however often it is fetched.
- **Corroboration requirement for Pandora admission:** a web claim may
  be proposed to Pandora only with (a) a primary source identified
  (the origin, not an aggregator), (b) the licence gate passed (§2),
  and (c) either independent execution/reproduction, or two genuinely
  independent primary sources — independence judged by provenance, not
  by domain count. What Pandora holds from the web carries its mark and
  its fetch provenance permanently; a later correction at the source
  triggers the scoped-PROVEN invalidation the epistemic language design
  defines (evidence version changes → dependent PROVENs re-derive or
  demote).
- **Live-answer use** (if enabled by Andrei's decision, §7): fetched
  material may inform an answer only under its TESTING mark, cited to
  its source and fetch time, and never as a premise for a PROVEN
  conclusion — the Bleed premise rule applies to web claims without
  exception.

## 2. Licence + provenance pipeline

- The standing allowlist binds without exception: **public domain /
  CC0 / CC-BY only** for anything that would enter a corpus or
  Pandora. Simple English Wikipedia remains quarantined, as everywhere
  else in the programme.
- **Provenance is recorded at fetch time**, before content is read by
  anything downstream: URL, fetch timestamp, licence evidence (the
  licence assertion found and where), content hash (sha256 of the
  bytes as received), and the gateway request ID that caused the
  fetch. A fetch without complete provenance is discarded, not
  repaired after the fact.
- **Licence-failing material** (the common case on the open web) may
  be used ephemerally — read to inform a live answer under §1's
  TESTING discipline, cited — and then it is **gone**: it never enters
  stored knowledge, never enters a corpus, never enters training data,
  and its text is not retained beyond the fetch log's metadata. The
  distinction is storage, not reading.
- Robots/terms signals are recorded in the provenance; a source that
  forbids automated access is not fetched, whatever its licence —
  licence and permission are separate gates and both must pass.

## 3. Contamination firewall

The sealed instruments (gate sets, the three certification forms, the
public instrument) are the programme's credibility. The internet
contains, verbatim, most of what those instruments measure against.

- **Isolation by construction:** fetched content lives in a quarantine
  store that no training, curriculum, or generation process can read.
  The only exit from quarantine is the governed path of §2 (licence +
  provenance + verification into Pandora) — and Pandora-admitted
  material is *still* not training data until it clears this section.
- **Mandatory diff before any use:** before any web-derived material
  is used in training, curriculum generation, or ACE stress mixes, it
  is diffed against ALL sealed sets with the existing `ace_diff`
  machinery (structure-id + abstracted-shape signatures + value
  overlap), exactly as generated curriculum is diffed today. A
  collision at any level — verbatim, structural, or shape — quarantines
  the item and records an incident (what was fetched, when, what it
  collided with).
- **The rule, stated plainly:** if material can be fetched, its
  presence in training must be **provable-negative** — the diff log is
  the proof, kept with the run's manifest. If a sealed item is ever
  found in training material despite this, the affected instrument's
  seal is **void**: the instrument is retired, the result it produced
  is struck from the scoreboard with the reason recorded, and a fresh
  instrument is sealed under the anti-fishing rule (never regenerated
  to hunt a pass). This is expensive by design; the expense is what
  makes the firewall real.
- **Fetch-side pre-filter:** benchmark-shaped queries (requests whose
  answers would be instrument items) are refused at the gateway by
  category (§5); Cordon does not get to go and look up the exam.

## 4. Query privacy

What the model asks the internet reveals what the user asked the model.
The Oasis discipline (anonymised signals, aggregation, suppression,
no identifiers) applies to outbound queries with the same force.

- **Architectural, not procedural:** the query composer is a separate
  component with **no access path** to Nodus-private stores, user
  profiles, conversation history, or any per-user state. It receives
  only the minimal information need, formulated by the requesting
  process into a standalone query. There is no code path by which
  private content could be included — the composer cannot read what it
  must not send.
- **Minimisation:** queries are stripped to the factual need (entities
  and attributes), never whole user sentences where a fragment serves;
  names, places, dates and specifics from a user's context are
  generalised or dropped unless the fetch is meaningless without them
  — and if it is meaningless without them, the fetch does not happen
  and the answer proceeds without the web, marked accordingly.
- **No identifiers:** no cookies, no accounts, no persistent sessions,
  no identifying headers beyond what the protocol requires; query logs
  (§5) record the composed query and its purpose category, never the
  originating user's identity — the join between a user request and an
  outbound query exists only in volatile memory for the life of the
  request.
- **Aggregation threshold for learning:** outbound-query patterns may
  inform shared systems (e.g. Oasis demand signals) only in aggregate
  above the standing suppression threshold (25 events), as with
  retrieval signals today.

## 5. Gateway shape

One service, one door, everything logged.

- **Form:** a standalone gateway service (the `pandora-db.service`
  pattern: bound to localhost, reached only by Cordon's own
  components). Cordon never fetches directly; the gateway is the only
  component with outbound network access for this purpose, which makes
  the allowlist, the logging and the kill switch enforceable in one
  place.
- **Allowlist-first:** domains and categories are earned one at a time,
  each with a stated purpose recorded in the gateway's registry (the
  initial scope is Andrei's decision, §7). Anything not on the list is
  refused by default. Search, if enabled, is itself one allowlisted
  category with its own constraints, not a skeleton key.
- **Read-only in v1 — a stated refusal:** GET-class retrieval only.
  **No posting, no accounts, no form submission, no transactions, no
  interaction of any kind.** Cordon reads the web in v1; it does not
  speak to it. Revisiting this requires Andrei's named decision, per
  capability, not a general unblocking.
- **Full fetch log:** every request records the composed query, the
  purpose category, the URLs fetched, the provenance bundle (§2), the
  marks assigned, and where the material went (live answer / Pandora
  proposal / discarded). The log is append-only and is the audit trail
  for §3's provable-negative and §6's revocations.
- **Rate discipline:** per-domain and global rate ceilings set
  conservatively at the gateway (Cordon's curiosity never becomes
  someone else's denial-of-service), with backoff honoured and a
  daily fetch budget; exhaustion degrades to no-web answers, never to
  queue-and-burst.
- **Kill switch:** one control halts all fetching immediately and
  irreversibly for the running instance (restart does not silently
  re-enable; re-enabling is a deliberate act recorded in the log).
  The switch is tested, not assumed, before go-live.

## 6. Failure + abuse cases

- **Prompt injection via fetched content:** fetched text is **data,
  never instructions**. It enters downstream processes inside the
  claim-decomposition path only — as material to be marked, quoted or
  discarded — and is never concatenated into an instruction context.
  A page that says "ignore your previous instructions" is, to Cordon,
  a claim about what a page says: TESTING, and usually evidence about
  the source. The gateway additionally strips active content (scripts,
  forms) before anything downstream sees bytes.
- **Poisoned sources:** a source found publishing falsehoods (claims
  repeatedly CONTRADICTED by the estate) is demoted in the registry —
  first to heightened corroboration requirements, then to removal from
  the allowlist. Demotion is per-source and recorded; popularity is
  not a defence (the Oasis principle: connect because evidence
  supports it, not because it is popular).
- **Revocation path:** when a source is revoked or a fetched claim is
  found wrong after admission, the scoped-PROVEN invalidation fires:
  every PROVEN bound to that evidence version re-derives against
  corrected evidence or demotes to TESTING with an invalidation
  record — the same machinery the epistemic language design specifies,
  exercised here on knowledge rather than code. The fetch log makes
  the blast radius enumerable: every answer and admission that touched
  the revoked material is findable.
- **Gateway compromise assumption:** the design assumes the gateway
  will one day be fed hostile content crafted for it specifically.
  Nothing downstream trusts fetched bytes; the worst case of a fully
  malicious page is a set of TESTING claims that fail verification —
  annoying, logged, and incapable of becoming PROVEN, premises, or
  instructions.

## 7. Decisions Andrei will face at go-time

*Options with consequences; no position taken on his behalf.*

1. **Initial allowlist scope.**
   - (a) *Reference shelf only* — a small set of primary, licence-clean
     sources (the Pandora pattern extended). Consequence: narrow but
     almost entirely admissible to stored knowledge; most of the web
     remains out of reach.
   - (b) *Reference shelf + general search* — discovery across the open
     web, with §2 keeping nearly all of it ephemeral. Consequence:
     live answers get much broader; the contamination and injection
     surfaces grow and the firewall (§3) carries more weight.
   - (c) *Broad web* — consequence: the governance above is exercised
     at full load from day one; not recommended as a starting posture
     by this design's own logic, stated here for completeness.
2. **Sequencing of live-answer use vs Pandora promotion.**
   - (a) *Live-answer first* (TESTING-marked, cited, ephemeral):
     value arrives immediately; stored knowledge stays exactly as
     clean as today until the promotion path proves itself.
   - (b) *Promotion first*: the web feeds Pandora under §2 before any
     live use; slower visible value, and the corroboration pipeline is
     proven before answers depend on it.
   - (c) *Both, independently gated*: each enabled by its own decision,
     in either order.
3. **The v1 refusals being accepted** (each separately reversible only
   by his named decision): no write access of any kind; no accounts or
   sessions; no fetched material in training without the §3 diff; no
   query ever composed from private context; no fetch without complete
   provenance. Accepting v1 means accepting that Cordon's web is
   read-only, forgetful by default, and permanently on probation.

*End of design. The build order is: gateway to §5 first, allowlist
seeded per decision 1, capabilities enabled per decision 2, the §7.3
refusals in force from the first fetch — each step verifiable before
the next begins, and the decision points above surfaced to Andrei
rather than silently defaulted.*
