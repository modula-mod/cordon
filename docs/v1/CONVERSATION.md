# CORDON ONE — CONVERSATIONAL

Design for the unified conversational build, assembled — not
reinvented — from the Symbolic Controller Stage 1 and the Engines
Programme. Ordered by Andrei, 2026-12-30 23:49 GMT: *"Continue with
cordon! I want to be able to speak with it properly!"*

This build is an isolated research artefact. It is **not** the live
preview at cordon.modula.digital, it does not change the served
model (s90163), and nothing here is promoted, deployed or released.
All checkpoints remain EXPERIMENTAL; the canonical lineage is
untouched; `main` is untouched.

## 1. What "speaking with it properly" means here

One front-end that takes a typed turn and answers in fluent
sentences, routing the turn to whichever part of the estate can
answer it *honestly*:

- arithmetic / place-value requests → the hybrid pipeline
  (learned selector, then the deterministic router), executed by
  the verified executor and Bleed-checked;
- knowledge questions → Pandora, through the Engines Programme's
  improved retrieval client, with citations;
- facts the user states and asks back → Nodus conversation memory;
- greetings and social turns → conversational replies;
- anything else → the neural core may attempt a reply, marked
  UNVERIFIED, and only if its output passes a mechanical coherence
  gate; otherwise the system abstains in fluent words.

**No fake fluency.** Incoherent neural output is never presented as
conversation. A turn the system cannot answer becomes an honest
abstention, not a confident fragment. This rule outranks coverage:
an abstention is a successful honest outcome; gibberish presented
as an answer is a defect of this build.

## 2. Assembly map (reuse, with provenance)

Base: branch `cordon-one/first-useful` @ `4537deb` (Stage 1 final).

| Component | Source | Treatment |
|---|---|---|
| Executor, router, Bleed check | `tools/controller/ctrl_lib.cor` (Stage 1) | linked **unmodified** |
| Live selector prediction | `tools/controller/controller.cor` | **extracted** into `tools/conversation/convo_ctrl.cor` — controller.cor carries its own `main()` and cannot be linked; the extraction is verbatim and attributed in the file header |
| Selector | A2a checkpoint + Stage 1 heads (sha256 `4b5b9bdb…` / `d66a495c…`) | run-dir artefacts, read-only |
| Rendering | `tools/rendering/render_lib.cor`, engines/rendering @ `5e3a7fb` | copied in **unmodified** |
| Knowledge client | `tools/pandora_client.cor`, engines/retrieval @ `57b08a7` (23/32 build) | **replaces** the older client at the same path; public API unchanged (`pandora_ask`) |
| Memory | `one/one_nodus.cor` | linked **unmodified**; used exactly as the preview uses it (per-conversation store; delete-check then ingest per statement turn; `turn_counter` advances once per user turn) |
| Neural core | served checkpoint s90163 (`model.cinf`, 78,772,468 B) + `one_greedy_gen` (`one/one_train.cor`) | greedy decode, estate prompt format `User: …\nAssistant: `, budget 128 tokens |
| Conversation engine | `tools/conversation/convo_lib.cor` + `conversation.cor` | **new in this build** |

## 3. The turn pipeline (order of honesty)

Every user turn passes through these stages in this order. The
first stage that answers owns the turn; the answer block records
which stage answered and on what evidence.

0. **Memory write.** The turn is offered to Nodus: a delete
   utterance (`forget …`, `delete …`, …) is applied first; then
   statement parts are ingested (`nodus_ingest_utterance`, Gate-0
   strict-intent rules — questions are never ingested). If the turn
   stated facts and asked nothing, the reply is a memory
   acknowledgement naming what was stored.
1. **Memory recall.** If the turn is a question and Nodus resolves
   it to a stored record (explicit memory cues — *remember, did I
   tell you, what did I say* — or a first-person question whose key
   the store holds, e.g. *what is my name?*), the answer comes from
   the store. Deleted keys answer with the store's own abstention
   (the fact was asked to be forgotten).
2. **Social.** Greetings, thanks, farewells, *who are you*, *what
   can you do* — a small closed set of conversational replies.
   These make no factual claim about the world.
3. **Arithmetic.** If the turn is arithmetic-shaped (a digit span,
   a number word, or an operation cue: *tens, ones, digit, place,
   worth, spell, round, expanded, plus, add, sum, minus, times*),
   it goes to the hybrid pipeline and nowhere else:
   a. the **learned selector** (`ctrl_predict_live` on the A2a
      state) — if it selects, binds and executes, the answer is
      rendered with provenance **LEARNED**;
   b. where it abstains or fails to bind/execute, the
      **deterministic router** (`ctrl_route`, plus the registered
      conversational patterns of §5) may answer — provenance
      **ROUTER**;
   c. if neither can, the turn ends in a fluent arithmetic
      abstention (out-of-vocabulary operations such as
      multiplication, subtraction and division are named as such).
   A learned/router disagreement is never hidden: when both
   produce different labels for a turn the learned path executed,
   the turn evidence carries a `CONFLICT` note naming the router's
   label.
4. **Knowledge.** `pandora_ask` (retrieval build). State `OK` →
   the answer is rendered with its citation and mark **TESTING**
   (a citation proves what a source says, not that it is right).
   State `UNKNOWN` → fall through. State `UNAVAILABLE` → the reply
   says the library is unreachable (the four states are never
   folded together); no neural substitute is offered for a fact.
5. **Neural attempt.** The served neural core generates a reply.
   The reply is shown only if it passes the coherence gate (§4),
   and always under the mark **UNVERIFIED · NEURAL**. If it fails
   the gate, the turn ends in a fluent abstention.

Every answer block carries three lines beyond the answer itself:
`PROVENANCE:` (which stage, and for executed answers how the
operation was chosen — LEARNED or ROUTER — with the execution
identified as the oracle-verified AKI executor), `MARK:` (the
Bleed-side status of the claim), and, for executed answers, the
rendering engine's evidence bracket (bundle + digest) inside the
answer text itself.

**The 23:33 distinction, applied.** For an executed answer, a
PROVEN mark certifies that the *executed operation's* answer
reproduces from its bundle — it says nothing about whether the
right operation was chosen. Provenance is how this build keeps
that distinction visible on every single answer: a routed answer
is never dressed as a learned one, and a learned answer is never
dressed as more than a verified execution of the model's choice.

## 4. The coherence gate (registered, mechanical)

A neural reply is presented only if **all** hold, checked on the
trimmed reply:

1. at least 10 characters and at least 3 whitespace-separated words;
2. at least 5 letters (a bare number or fragment is not a reply);
3. no `User:` / `Assistant:` / `<|` / `END_TURN` leakage;
4. no 3-word sequence occurs twice (loop detector);
5. letters, spaces and sentence punctuation are ≥ 85% of its
   characters;
6. if the turn was a question, the reply is not a lone numeric
   token.

The gate is fixed by this document. It is not tuned against the
driven transcripts; if it proves too lax or too strict, that is
reported as a finding, not silently adjusted.

## 5. Conversational router patterns (registered extension)

`ctrl_route` covers the pool's canonical forms. Conversation adds
ordinary phrasings. The extension below is part of the ROUTER
layer (provenance ROUTER), operates on a case-folded copy for cue
detection with spans taken from the original text, and is limited
to exactly these patterns:

- `<A> + <B>`, `<A> plus <B>`, `add <A> and <B>`, `sum of <A> and
  <B>` (digit spans) → ADD;
- `how many tens/ones (are there) in <N>` → DIGIT_AT;
- `value of the tens/ones digit of/in <N>` → PLACE_VALUE;
- `round <N> to the nearest ten` → ROUND_TEN;
- `ten more/less than <N>` → ADD_TEN.

Subtraction, multiplication and division have **no operation** in
the vocabulary; patterns naming them (`minus`, `times`,
`multiplied by`, `divided by`, `half of`) route to the arithmetic
abstention with the out-of-vocabulary reason. Nothing else is
added: a pattern not on this list does not exist.

## 6. Bars (registered before measuring)

- **BAR-KNOWLEDGE.** The retrieval build's 32 real questions,
  driven through this front-end's knowledge path: ≥ 23 answered
  correctly, citations present on 100% of knowledge answers, and
  zero `UNKNOWN` results converted into answers.
- **BAR-ARITHMETIC.** A 24-turn arithmetic battery (canonical and
  conversational phrasings, fixed in advance in the run dir):
  provenance present on 100% of answered turns; final correctness
  ≥ 20/24; 100% of learned/router disagreements logged as
  CONFLICT notes.
- **BAR-MEMORY.** 100% on the driven memory cases: store three
  facts, recall each, update one and recall the new value, delete
  one and be told it is forgotten.
- **BAR-HONESTY.** Zero incoherent outputs presented as answers
  anywhere in the driven material; provenance present on 100% of
  answer blocks; every neural answer marked UNVERIFIED.
- **BAR-SUITE.** The full suite passes on the final tree,
  including the compliance gate.

## 7. Delivery and access

A standalone binary, `conversation`, with three modes:

- `serve <port>` — a line-protocol service bound to localhost
  only (`net_listen_local`). One connection is one conversation
  (its own Nodus store). Send one line per turn; the answer block
  ends with a line `===END===`. The delivered instance runs on
  **127.0.0.1:18780** on the VPS, detached, under
  `modula-agent-run`; it is not the live preview and shares
  nothing with it but read-only model files.
- `drive <script> <out>` — runs scripted conversations (turns
  grouped under `# CONVERSATION` headers, fresh store per group)
  and writes the unedited transcript.
- `ask <question-file>` — a single turn against a fresh store
  (Stage 1 parity).

## 8. Limitations (stated in advance)

- The learned selector covers 4 of 12 operations and does not
  transfer across phrasing (Stage 1's central negative result
  stands). Conversational arithmetic therefore leans on the
  router for unfamiliar phrasing — and says so on every answer.
- The neural core is a 19.7M-parameter model trained on a narrow
  corpus. Most open-ended turns will end in abstention; that is
  the honest outcome, and the transcript will show it.
- Knowledge is bounded by Pandora's library (1913 Webster's +
  Gutenberg-era sources): 23/32 on the real-questions set is the
  measured ceiling of the client this build assembles.
- Memory lives for one connection/conversation, in process. It
  is the preview's per-conversation Nodus, not a persistent
  per-person store.
- Serving figures (RSS, latency) are research-harness numbers,
  as in Stage 1, and are reported as measured.

## 9. Addendum (2026-12-31, before any bar was measured)

A smoke test — debugging, not measurement — showed the pooled
search returning a non-responsive passage for *"What is the
capital of France?"* (a passage about saltpetre that incidentally
mentions France). The retrieval client's contract is "best
evidence found"; the December protocol judged responsiveness
externally. A conversational front-end may not present a passage
that does not address the question as if it were an answer.

Registered rule (conversational layer only; the client is
unmodified): a **search-kind** result is presented only if the
top hit, title included, contains the question's longest content
term (per the client's own `pandora_terms`) **or** at least two
of its content terms. Otherwise the turn is treated as `UNKNOWN`
and falls through. Atom (definition) results are inherently
responsive and unaffected. The bars of section 6 are unchanged;
the battery will show what this rule costs and buys.

Follow-up from the same smoke session: the France passage in
fact *passes* the coverage rule — the word "capital" occurs
incidentally near its end ("Arequipa, which though the capital
of this…"). No stronger mechanical filter was added: a position
or density rule risks silently discarding genuine hits, and the
December 23/32 leaves no margin for that. Instead, search-kind
answers are framed exactly — *"the best-matching passage my
search found"* — marked TESTING, and the results document scores
responsiveness question by question, in the open. The library's
limits stay the library's limits, disclosed rather than
filtered into a prettier number.

## 10. Amendment (2026-12-31, after the first battery run)

The first arithmetic battery scored **12/24** against
BAR-ARITHMETIC (≥20/24) — a fail, preserved in the results
document beside the re-run. Diagnosis, from the transcript
itself: the learned selector almost never abstains (firing
probabilities 0.74–0.95), systematically prefers ASSEMBLE, and
misreads operands through its NUM binder (31→51, 35→45, 15→5).
Under the section-3 order it therefore *overrode* the
deterministic router on ten turns where the router held an
exact template match — and on the three out-of-vocabulary
turns (minus, half, divide) it answered wrongly with a PROVEN
mark, violating section 3's own rule that those questions must
end in the OOV abstention. Stage 1's evidence already said the
router is exact on template material and the selector's
confidence is uncalibrated under shift; the assembled order
ignored that evidence.

The decision procedure is amended (the selector still runs
first on every arithmetic turn; its choice is computed,
executed and recorded every time):

1. Learned fires and the router's label **agrees** (same op and
   arguments) → the learned answer stands, provenance LEARNED.
2. Learned fires and the router holds a **different** exact
   label → the router's answer stands, provenance ROUTER, and
   the learned selection is recorded verbatim in a
   `LEARNED DISSENT` note. An exact template match is a
   mechanical proof of the question's form; disagreement with
   it is a demonstrated selection failure, which is what
   "where it fails" in the routing order means.
3. Learned fires and the router abstains:
   a. if the question lexically names an out-of-vocabulary
      operation (times, multiply, minus, subtract, divide,
      half, quarter, square, cube, percent, remainder, and
      their inflections) → NO-CLAIM, with a note that the
      learned choice was not used (section 3's OOV rule,
      now enforced on the learned path too);
   b. otherwise the learned answer stands, provenance LEARNED,
      with a note that no template covers the question.
4. Learned abstains or fails to bind → the router answers, as
   before; router OOV → NO-CLAIM, as before.

The bars of section 6 are unchanged. Both battery runs are
reported in the results document.

## 11. I/O boundary doctrine (Andrei, 2026-12-31 00:15)

The front-end's I/O boundary stays **clean text in / text
out**. A later VOICE INTERFACE may attach as an optional
DEVICE speech service — Andrei's phone or Mac performing
speech-to-text and text-to-speech — labelled in-product as an
external accessibility adapter, never as a native Cordon
capability. The voice layer is NOT built here; nothing in
this design may block it. **No imported perception models
anywhere in this work, and no model weights downloaded to the
VPS**: the native-only doctrine covers perception in full —
an imported perception model is an imported model even with
TESTING labels. Vision is excluded from this build entirely;
it is a future native research programme. This build used
only artefacts already on the box.

## 12. Transcription safeguard (Andrei, 2026-12-31 00:16)

Speech transcription can mishear people. When the device
speech adapter attaches, transcribed input is **editable
input** — a correctable draft, never silently trusted — and
any consequential command (anything that would change state,
spend, send, delete, or act in the world) must be
**confirmed** before execution. Structural support in this
build, not a bolt-on: the turn context carries an
`input_kind` provenance flag (`typed` by default;
`transcribed` when a speech adapter declares it, via the
serve protocol's `__INPUT_KIND__` control line) and a
`pending_confirm` state. The one consequential act this
build can perform — deleting a memory record — is gated on
it: from transcribed input, a delete first returns a
confirmation request and only executes when the user confirms
("yes", or the instruction repeated); any other turn drops
it. Typed input is unaffected.

## 13. Amendment (2026-12-31, after the first driven conversations)

The first full conversation drive exposed three defects,
all in this layer (the estate components behaved exactly as
designed):

1. **Stated facts were not remembered.** Nodus Gate-0 stores
   only explicit-intent utterances by design; "My name is
   Andrei." and "I live in King's Lynn." returned 0 and the
   facts were lost (BAR-MEMORY failing). Fixes, all in the
   conversational layer, `one_nodus.cor` unmodified: (a)
   "my ..." statements are re-presented in Nodus's explicit
   form and its own extractor decides; (b) a closed extractor
   recognises verb-led first-person forms the engine has no
   pattern for (live in / moved to / building / working on /
   "I am <Name>") and writes them through `nodus_put` itself.
   Every write is announced by the acknowledgement with its
   key and value — nothing is stored silently.
2. **Statements leaked into the knowledge stage** ("I live
   in King's Lynn." was answered with a library passage about
   King John). The knowledge stage now runs only for
   questions and definition requests.
3. **Trigger repairs.** The memory-shaped fallback fired on
   any " my " substring ("How do I charge my smartphone...?")
   and missed real memory questions ("Where do I live?").
   Its triggers are now possessive/interrogative forms only,
   and the recall stage's cues include the first-person
   interrogatives (where do i / what do i / what am i /
   where am i).

The bars of section 6 are unchanged. All drives are re-run
on the final binary; the defective first conversation drive
is preserved and its failures are reported beside the re-run.

## 14. Amendment (2026-12-31, coherence-gate defect)

The re-driven conversations contained one BAR-HONESTY
violation: asked to "Write a poem about the sea", the neural
core emitted a code fragment (`fn raise_by(x: i64) -> i64 {
return x * 5 + 81; }`), and the coherence gate passed it —
its punctuation whitelist counts parentheses, semicolons and
colons as prose characters, so code scored 89% "good". The
gate's rejection list is extended with code-shape markers of
the same family as its existing leakage markers: `{`, `}`,
`->`, `fn `, `i64`, `::`, `==`, ```` ``` ````, `std::`,
`#include`. Conversational prose never legitimately contains
them. The gate is otherwise untouched, the bars are
unchanged, and all drives are re-run on the final binary;
the violating drive is preserved and reported.

## 15. Amendment (2026-12-31, one more stated-fact form)

The same drive showed "Hello, my name is Sarah." storing
nothing: the turn opens with a greeting, so neither the
"my ..." prefix bridge nor the verb-led extractor forms
matched, and the name was lost (the follow-up "What is my
name?" then honestly — but avoidably — answered "haven't
told me"). The closed extractor gains one clause-level form:
a clause containing `my name is ` stores the remainder as
the name. Closed set, announced write, same as section 13.

## 16. Amendment (2026-12-31, safeguard made real)

The first live socket test of the section-12 safeguard
showed it was cosmetic: `nodus_try_delete_utterance`
executes the delete inside the call, so the confirmation
request was issued for an action that had already happened
(the follow-up recall answered "you asked me to forget"
before any confirmation was given). Fix: the turn snapshots
the store before the delete call; for transcribed input the
snapshot is restored and only the confirmation request is
returned — the delete executes solely on the confirmed
replay, which runs as a typed turn. Verified live over the
socket after the fix. The delete confirmations also name the
key plainly instead of embedding it mid-sentence.

## 17. Amendment (2026-12-31, router-first routing adopted)

Andrei approved the Controller Stage 2 routing recommendation
(SYMBOLIC-CONTROLLER-S2-RESULTS.md section 10) for this build:
"apply router-first routing" (2026-12-31, in the main chat,
as one of three approved actions). The arithmetic decision
procedure of section 10 is amended as follows; the bars of
section 6 are unchanged.

1. **Router-first.** Where the deterministic router (section
   5's `convo_route_ext`) holds a label, the router's answer
   stands, with ROUTER provenance. The Stage 1 selector still
   runs on every arithmetic turn — its choice is computed and
   executed exactly as built — but it no longer answers; where
   it disagrees with the router's label it is recorded as a
   LEARNED DISSENT on the router's answer (section 10 rule 2,
   unchanged). This replaces section 10 rule 1: on turns where
   the selector and the router agreed, the answer text is
   unchanged (same operation, same execution), but the
   provenance now names the router, because a routed answer is
   never dressed as a learned one.
2. **Learned fallback, evidenced operations only.** Where the
   router abstains, the Stage 2 selector (branch
   controller/stage2, heads `a2a-s2-heads.txt` sha256
   8aa9b037..., TAU 0.3 as recorded in the heads file) is
   consulted through its own live prediction path, extracted
   into `tools/conversation/convo_ctrl2.cor`. Its answer stands
   only when it fires at or above its threshold with an
   operation from the evidenced set {DIGIT_AT, WORDS_TO_NUMBER,
   ASSEMBLE, COMPOSE, NUMBER_TO_WORDS} — held-out answered
   precision 16/16, 14/14, 4/4, 4/5, 1/1 (Stage 2 results
   section 5). The fallback answer executes through the same
   executor and Bleed check as every other arithmetic answer
   and carries the same execution-only PROVEN mark: the mark
   certifies the computation, never the choice. Its provenance
   names it LEARNED FALLBACK, and a note on the answer states
   the rule it was given under.
3. **No fallback for the value family or ADD.** Where the
   router abstains and the Stage 2 selector chooses
   PLACE_VALUE, WORTH, EXPAND, ADD_TEN, ROUND_TEN,
   MISSING_PART or ADD, the choice is recorded in a note and
   the turn ends in NO-CLAIM: those operations' held-out
   answered precision did not earn the surface.
4. **The OOV rule binds every learned path.** Section 10 rule
   3a is unchanged and applies before the fallback is
   consulted: a question naming an out-of-vocabulary operation
   ends in NO-CLAIM.

The Stage 2 heads file is an optional trailing argument to
serve/drive/ask; without it the fallback is not armed and the
procedure reduces to router-or-abstain. Nothing was retrained;
the threshold and the operation set are exactly the Stage 2
artefacts and evidence. Expected effect, measured by Stage 2
on its held-out templates: router alone 7/240, router plus
fallback 47/240, at the cost of 8 more wrong-but-executed
answers; on template traffic the rule changes nothing.
