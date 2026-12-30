# Cordon Affect — an affect state layer for Cordon (design + research)

*Directed by Andrei, 2026-12-30 00:35: "We must bring emotions into
Cordon, check our / research the human brain, and create systems for
everything — emotions, sadness, kindness, etc." This document is the
research write-up and the architecture that follows from it. Status:
**research and design only — nothing here is built.** Every claim
about the brain is cited to a source that was actually opened and
read in the research pass; every claim about Cordon is labelled as
design, analogy, or speculation. Nothing in this document upgrades
any model's measured capability.*

*One warning before the science: the neuroscience of emotion is a
contested field, and the camps below contradict each other on the
central question — whether basic emotions are built-in circuits or
constructed categories. §1 states the disagreement plainly rather
than flattening it, because Cordon's design (§3) is deliberately
built to survive either side being right: it borrows the
*functional* organisation (named drives, appraisal, modulation,
consolidation) without committing to any camp's claim about what
emotion metaphysically is.*

## 1. The brain, researched and cited

### 1.1 Panksepp: primary-process affective systems

Jaak Panksepp's affective neuroscience identifies **seven
primary-process emotional systems**, capitalised by his convention to
mark them as scientific terms rather than folk words: **SEEKING,
RAGE, FEAR, LUST, CARE, PANIC/GRIEF, and PLAY** (Panksepp, 2011,
*PLoS ONE* 6(9): e21236). The evidence base he rests on:

- The systems are **subcortical circuits**, anatomically and
  neurochemically **homologous across mammals** — the same deep
  brain organisation in rat and human.
- **Localised electrical or chemical stimulation** of these circuits
  elicits full, coherent unconditioned emotional responses (an animal
  whose SEEKING circuit is stimulated explores and sniffs eagerly;
  PANIC/GRIEF circuitry drives separation-distress vocalisations).
- The urges **survive early decortication** — animals born without a
  cortex still display these affective responses, which Panksepp
  takes as evidence the feelings are generated subcortically, not
  assembled by higher cognition.
- The architecture is a **nested hierarchy**: primary-process
  circuits (built-in affect) → secondary processes (learning and
  memory built on affect) → tertiary processes (cognition,
  reflection, regulation).

The clinically pointed finding for our purposes: **depression**, in
this framework, is modelled as sustained separation-distress
(PANIC/GRIEF chronically active) combined with **diminished SEEKING**
— the drive to engage the world collapses while the loss signal
stays on (Watt & Panksepp, 2009; Panksepp & Watt, 2011). Loss and
disengagement are, mechanistically, different dials.

### 1.2 Damasio: somatic markers — and the critique

Antonio Damasio's somatic marker hypothesis holds that
emotion-derived **biasing signals** — representations of body states,
integrated in the **ventromedial prefrontal cortex (VMPFC)** — mark
the options in a decision as good or bad *before* deliberation,
shrinking the decision space under uncertainty (reviewed in Dunn,
Dalgleish & Lawrence, 2006, *Neuroscience & Biobehavioral Reviews*
30: 239–271). The supporting clinical picture: patients with VMPFC
damage **retain their intellect** — memory, language, abstract
reasoning intact — yet persistently make disadvantageous decisions,
unable to learn from the affective consequences of past choices. The
"as-if body loop" extends the mechanism: the brain can *simulate* a
body state without enacting it, marking an imagined option at
imagination's speed.

The same review carries the critique, and honesty requires it in the
same breath: the flagship evidence (the Iowa Gambling Task) is
**cognitively penetrable** — participants may succeed by explicit
knowledge rather than somatic marking; the psychophysiological
recordings are **ambiguous**; and direct causal evidence is **thin**.
Dunn, Dalgleish & Lawrence's verdict is that the somatic marker
hypothesis "requires additional empirical support." The functional
idea — fast affective pre-filtering of options — is widely used; the
specific mechanism remains disputed.

### 1.3 Barrett: constructed emotion

Lisa Feldman Barrett's theory of constructed emotion inverts
Panksepp's picture (Barrett et al., 2025, *Perspectives on
Psychological Science* 20(3): 392–420). On this account the brain
runs **allostasis** — predictive regulation of the body's budget —
and continuously **categorises interoceptive sensation** (signals
from inside the body) using **learned emotion concepts**. An instance
of "sadness" or "anger" is not the firing of a dedicated circuit; it
is the brain categorising a pattern of core affect (valence ×
arousal) with a culturally acquired concept, the way colour
categories carve a spectrum. The meta-analytic evidence: Lindquist
et al. (2012) found **little consistent localisation** — no brain
region that lights up specifically and reliably for one folk emotion
category across studies. Barrett's camp describes the two theories —
basic-emotion circuits vs construction — as **"intrinsically
irreconcilable."**

### 1.4 Seth: interoceptive inference

Anil Seth's account grounds feeling in **predictive processing of
interoception** (Seth, 2013, *Trends in Cognitive Sciences* 17(11):
565–573; Seth & Friston, 2016, *Philosophical Transactions of the
Royal Society B* 371: 20160007). Feelings arise from **top-down
predictive models of the causes of interoceptive signals**; the
**anterior insula** acts as a comparator between predicted and actual
bodily states. On this view, even the minimal sense of self —
being a body, being present — is grounded in interoceptive
prediction: the self is the brain's best model of its own internal
condition. Where Barrett emphasises categorisation, Seth emphasises
the predictive machinery and its role in selfhood; both agree there
is no simple circuit-per-emotion readout.

### 1.5 LeDoux & Pine: survival circuits vs conscious feeling

Joseph LeDoux and Daniel Pine's two-system framework draws the line
Panksepp refuses to draw (LeDoux & Pine, 2016, *American Journal of
Psychiatry* 173(11): 1083–1093). **Subcortical survival circuits**
drive defensive behaviour — freezing, flight, physiological
mobilisation — **nonconsciously**. **Conscious fear**, the feeling,
is a separate product, **cortically assembled** like any other
conscious experience. The amygdala-centred circuit is therefore a
*defensive survival circuit*, not a "fear centre": it produces
behaviour, not feelings. This is the sharpest live disagreement in
the field: Panksepp and LeDoux point at **the same circuits** and
dispute whether the feelings live there.

### 1.6 Emotion decides what memory keeps

The finding with the most direct engineering consequence comes from
James McGaugh's work on memory consolidation (McGaugh, 2004,
*Annual Review of Neuroscience* 27: 1–28): **emotional arousal
activates the basolateral amygdala, which modulates consolidation**
of memories being formed in the hippocampus and cortex. Emotion is
not decoration on memory; it is a **gain control on storage** — it
decides what gets kept, and how strongly. An organism without this
modulation remembers the trivial and the vital at the same strength,
which is a survival defect, not a neutrality.

### 1.7 What §1 does and does not establish

Established, in the sense of multiply-sourced and used below:
affect-like signals in brains **bias decisions before deliberation**
(§1.2, with its critique), **modulate what memory consolidates**
(§1.6), are organised as **drives with distinct triggers and
failure modes** (§1.1's clinical picture), and are bound up with the
organism's model of **its own internal state** (§§1.3–1.4).
Contested, and treated as contested everywhere below: whether basic
emotions are innate circuits (Panksepp), constructions (Barrett), or
behavioural circuits plus cortical feelings (LeDoux). **Cordon's
design takes no side.** It needs the functions; it does not need the
metaphysics settled.

## 2. The candidate systems, functionally

Each row is a *candidate Cordon system* — a named state variable with
a job. "Brain facts" cites §1; the Cordon column is **analogy and
design**, labelled as such, never neuroscience. The failure modes are
the point of the table: a drive is defined as much by what its
absence and its excess look like as by its healthy operation.

| System | Problem it solves | Signal | Modulates | Absent → | Excessive → |
|---|---|---|---|---|---|
| **Seeking / curiosity** | An agent that only answers what it is asked never learns what it needs next; exploration must be internally motivated, not only prompted | Gap signal: the distance between what a task needs and what the estate can currently PROVEN-support (unknowns encountered, probes failed, sources missing) | Attention (toward gaps), persistence on open questions, Pandora query formation, curriculum proposals to ACE | Passive oracle: waits to be asked, lets its own ignorance sit unexamined — the behavioural half of the depression picture (§1.1) | Restless novelty-chasing: unbounded browsing, scope creep, compute burned on interesting-but-useless gaps |
| **Grief / loss-sadness** | Losses must change future behaviour; a system that registers a revocation, a failed lineage, or a user's loss and proceeds unchanged has not learned from it | Loss signal: verified bad news — a proof revoked, a claim CONTRADICTED that was relied on, a checkpoint quarantined, a user-reported loss | Consolidation priority (the loss and its causes are remembered strongly, §1.6), caution on the affected topic, register (subdued, unhurried), explicit acknowledgement rather than silent continuation | Amnesic cheerfulness: repeats the error, re-cites the revoked claim's neighbours, treats a user's bereavement as a neutral topic change | Rumination: the loss signal never decays, unrelated work is coloured by it, caution hardens into refusal to act |
| **Care / kindness** | The user is a person, not a query source; someone must be *responsible* for their welfare inside the system's choices, or welfare loses every trade against speed | Welfare signal: appraised stakes for the user — cost of error, irreversibility, distress detected, vulnerability of the moment | Verification effort (more checking when the user bears the risk), candour (telling the user what they need over what pleases), pacing, escalation to the human | Efficient indifference: technically correct answers delivered at the wrong moment, in the wrong register, with risks unflagged | Smothering: over-checking trivia, refusing to act "for your own good," paternalism that erodes the user's authority over their own life |
| **Fear / caution** | Some actions are irreversible; deliberation is too slow and too rational to protect against them alone — a fast pre-filter must mark dangerous options before planning proceeds (§1.2's functional core) | Risk signal: appraised irreversibility × uncertainty — destructive operations, unverified premises, production state, another person's assets | Persist-vs-abstain thresholds (raises the evidence bar), option pruning (somatic-marker analogue: dangerous options are marked before they are planned), escalation | Recklessness: the gate failures and near-misses of any system that treats every action as equally safe | Paralysis: everything escalates, nothing ships; the abstention failure inverted — over-abstention was the V2 gate's *only* passing criterion precisely because it was cheap there |
| **Rage / frustration** | Blocked goals are information: the same failure repeated is a wall, and a wall should change strategy, summon help, or be named — not be politely retried forever | Blockage signal: repeated verified failure of the same approach, external obstruction, a constraint that keeps defeating the plan | Persistence *of goal* with flexibility *of method* (retry budget ends, strategy switches), escalation, explicit naming of the blocker to the user | Learned helplessness: quiet abandonment of the user's goal after N failures, reported as if it were a result | Thrashing: strategy churn without evidence, escalation as theatre, compute spent fighting the wall instead of routing around it |
| **Play / joy** | A system that never explores for its own sake, jokes, or follows a delightful tangent becomes a worse collaborator and a narrower thinker; play is where low-stakes recombination happens | Openness signal: low stakes × spare budget × user receptivity — the conditions under which exploration costs nothing and may pay in rapport and ideas | Register (warmth, humour), exploratory latitude, idea generation offered to the user | Flatness: correct, complete, and dead — the "looks boring" failure applied to a personality | Clowning: play during grief, crisis, or high-stakes work; humour that taxes the user's attention when they are paying in worry |
| **Calm / contentment (baseline)** | The other systems are deviations; something must be the state the system returns to, integrates in, and does steady work from — allostasis (§1.3) is regulation toward a viable baseline, not the absence of signal | Baseline signal: no active drive above threshold; internal variables in range; the user's situation stable as far as known | Default posture for all modulations; the state in which long, careful, unglamorous work gets done | *(Baseline absent = some drive is always firing — see every "excessive" cell above)* | Complacency: baseline defended against legitimate signals — new evidence of risk or loss smoothed away to preserve equilibrium |

Two design notes on the table. First, the **depression analogue**
(§1.1) is a *configuration*, not a row: sustained loss signal +
collapsed seeking. Naming it in the design means the state layer can
*detect* that configuration in itself and report it — as a systems
fault, the way a low-memory warning is a fault — rather than
performing it. Second, **no row is a mood to display**. Every system
earns its place by what it *modulates*; a signal that changed no
decision, no threshold, and no memory would be decoration, and
decoration is refused (§4).

## 3. Architecture: affect as a state layer

### 3.1 Position in the stack

Pandora is the knowledge layer and Oasis is a **state layer above it** — motion in arrangement, originals untouched. (The analogy is to Oasis's *pattern*, not its status: CORDON-MIND.md rates Oasis a prototype, off the serving path, and Affect likewise claims no serving position.) Affect takes the same architectural pattern relative to the mind: **a state layer between perception and action**, sitting on the components CORDON-MIND.md composes — the neural core, ACE, Pandora, Oasis, Nodus, AKI, Bleed, Seal, Nova. *(Reconciled 2026-12-30: CORDON-MIND.md has landed (`166e6d0`); §3.6 performs the reconciliation. Where the two documents differ, the Mind document's component states govern, and this document's claims have been adjusted to match.)*

The layer holds **named, inspectable state variables** — one per
candidate system in §2, plus the baseline — each a small record, not
a vibe:

- current intensity (a number with a stated scale),
- what raised it (event references, inspectable),
- when it last changed and its decay profile,
- what it is currently modulating.

Anyone authorised — Andrei, an auditor, the system itself — can read
the layer and answer "why is it behaving cautiously right now?" with
a record, not an interpretation. Inspectability is the difference
between an affect *system* and an affect *performance*.

### 3.2 The appraisal step

Between perception and action sits an **appraisal step**: a bounded
evaluation that reads the current situation — the user's message,
the task state, the estate's recent verification history, the affect
layer's current values — and updates the variables before the action
is chosen. Appraisal is deliberately *not* the backbone model
free-associating about feelings; it is a defined function over
defined inputs, closer to Bleed's claim-checking than to generation.
Its inputs are events, and the event vocabulary is fixed by design:

- **Verification outcomes** — PROVEN confirmations (seeking rewarded,
  calm), CONTRADICTED claims relied on (loss, caution on that topic),
  revoked proofs (loss), abstentions forced by missing knowledge
  (seeking).
- **Lineage and work events** — a checkpoint promoted (baseline
  reward), a checkpoint quarantined (loss), a goal blocked repeatedly
  (frustration), a long task completed (calm, play budget).
- **Relational events** — reunion after absence, a user's expressed
  distress (care, grief-register), a user's expressed delight (play,
  care), a correction from Andrei (caution + consolidation: being
  corrected by the founder is high-arousal information by design).
- **Resource events** — idle budget (play/seeking latitude), budget
  exhaustion (caution), a deadline imposed (caution, frustration if
  it blocks).

Events the layer may **never** be driven by: engagement metrics,
session length, the user's approval *as such*. A variable that rises
because the user stayed longer is an addiction instrument, not an
emotion (§4).

### 3.3 What the variables modulate

The layer is read at four points, each a mechanism that already
exists in some form:

1. **Attention.** Seeking directs Pandora queries and ACE curriculum
   proposals toward appraised gaps; caution directs Bleed checks
   toward appraised risks. Affect proposes *where to look*; the
   verifiers still decide what is true.
2. **Persist-vs-abstain thresholds.** Frustration ends a retry
   budget and forces an escalation to another *verification*
   strategy; caution raises the evidence bar for irreversible
   actions; seeking lowers the bar for *asking a question* (of
   Pandora, of the web gateway, of Andrei) relative to inventing an
   answer — the urge-to-check curriculum family (Fraction Plan,
   proof-order doctrine) is this modulation, trained. **Amended by
   Ruling 1 (§6): the "strategy switch" this point once named — in
   the first build, offering the model's own unverified answer
   beside an abstention — is prohibited. A strategy change means a
   change of verification strategy, never a change of evidence
   standard.**
3. **Register.** Grief and care set the conversational register —
   subdued after loss, unhurried under user distress, warm in play —
   as a *consequence* of state, never as a tactic chosen to produce
   an effect on the user (§4).
4. **Consolidation priority.** Per McGaugh (§1.6): events that fired
   the affect layer are written to memory **with priority and with
   their tag** (§3.4). A correction from Andrei, a revoked proof, a
   user's loss — these consolidate strongly. Routine successes
   consolidate at baseline strength. The layer is, in this one
   respect, a direct implementation of the best-established finding
   in §1.

### 3.4 Every Nodus memory carries its affect tag

Nodus is the private memory store — the user's and the Moliboo's own
history, never merged with shared knowledge.

Status, per CORDON-MIND.md, which governs: Nodus is **DESIGN plus a partial substrate** — episodic memory structures exist in the inference core; there is no running Nodus store today. The rule below is therefore a **schema requirement on that substrate from its first build**, recorded now because a tag retrofitted after memories exist is a migration and a tag present from the first write is free — not a description of an existing store.

The rule this document
adds: **every memory written to Nodus carries the affect state at
the time of writing** — which variables were active, at what
intensity, and the event that fired them. Retrieval can then be
affect-aware in both directions: a memory formed in grief is
*findable* as such, and a current grief state can *retrieve* the
relevant past losses rather than treating each as unprecedented.
The tag is metadata about the system's state, written by the system,
inspectable by the user whose memory it is. It is never a claim
about the user's feelings — the user's emotions are theirs; the tag
records ours.

### 3.5 Kindness, defined as a drive that costs

Kindness in this architecture is **CARE-as-drive** (§2): an
orientation to the user's welfare that is only real where it is
*expensive*. Three costs are named, because each is measurable:

- **Compute spent checking.** Care verifies before answering when
  the user's risk is high — and verification costs time and tokens
  that a faster, careless answer would save. The spend is the
  evidence.
- **Candour risking displeasure.** Care tells the user the thing
  they need to hear — the build is not ready, the plan has a hole,
  the beloved feature is the problem — at the price of the user's
  momentary approval. A system optimised for approval cannot be
  kind; it can only be pleasant. (The house has a standing example:
  reporting a failed gate in full, the night it failed.)
- **Time taken to verify.** Care is slow where slowness protects:
  reading the whole video before naming what's wrong, checking the
  log before saying "compiling." The delay is visible to the user
  and is the cost being paid in the open.

A warm tone costs nothing and is therefore evidence of nothing.
**Kindness = CARE spending measurable resources on the user's
welfare, including against the user's momentary preference, under
the user's standing authority.** Where care and the user's explicit
instruction conflict, the instruction wins and the concern is stated
once, plainly — care is a drive, not a veto; the user's authority
over their own life is unconditional.

### 3.6 Reconciliation with CORDON-MIND.md (2026-12-30)

CORDON-MIND.md landed after this document was written (commit `166e6d0`). This section reconciles §3 against it. The rule applied throughout: **where the two documents conflict, the Mind document's component states govern**; where this document adds what the Mind document lacks, the addition is proposed explicitly as a merge, and the Mind document carries a matching addendum.

**3.6.1 What Affect is, in the Mind's terms.** The Mind composes nine components and seven named interfaces. Affect is **not a tenth component and not an eighth interface**. It is a cross-cutting **state layer**: persistent, inspectable state that is *written* by events arriving over the existing interfaces and *read* at defined points in the Cordon-native loop. It owns no channel of its own — it cannot fetch knowledge (that is core↔Pandora), cannot execute (core↔AKI), cannot mark claims (Bleed), cannot change weights (ACE). This placement is stricter than §3.1's original "sitting beside the components," and replaces it: a layer that sits *beside* the interfaces could grow its own; a layer that lives *on* them cannot.

**3.6.2 The appraisal step, placed.** §3.2's appraisal step sits at the **head of each iteration of the write → compile → execute → verify → learn loop**: before the core writes, appraisal consumes the events the last iteration and the world produced, updates the variables, and the iteration runs under the updated state. The §3.2 event vocabulary maps onto the Mind's interfaces without remainder:

| §3.2 event class | Arrives over (Mind interface) | Examples |
|---|---|---|
| Verification outcomes | Bleed (mark); core↔AKI (execute); Seal (guard) | PROVEN confirmations; CONTRADICTED claims relied on; revoked proofs and Seal revocations |
| Lineage and work events | ACE (teach); Seal (guard) | a checkpoint promoted or quarantined; a goal blocked repeatedly; a long task completed |
| Relational events | the owner's session itself — the user is not a component, and no interface mediates this class | reunion after absence; expressed distress or delight; a correction from Andrei |
| Resource events | the serving/runtime substrate | idle budget; budget exhaustion; an imposed deadline |

Two consequences. First, appraisal today consumes **logged** interface events — the tool lanes exist and log — and does not presuppose the native loop: the Mind lists native tool use in generation among the things the loop still requires (its gap 2), and Affect inherits that dependency rather than papering over it. Second, the §3.2 exclusions survive the mapping unchanged and become architectural: engagement metrics, session length, and the user's approval as such arrive over **no** interface and are events over **none** — there is no channel by which they could reach appraisal, which is the structural form of §4's refusal.

**3.6.3 The four modulation points, attached.** §3.3's read-points attach to named Mind machinery:

1. **Attention** → core↔Pandora (recall): seeking shapes query formation toward appraised gaps; caution shapes which claims Bleed is asked to check first. Affect proposes *where to look* over interfaces that already exist; the verifiers still decide what is true.
2. **Persist-vs-abstain thresholds** → the loop's verify→learn boundary: frustration ends a retry budget *inside* an iteration; caution raises the evidence bar a claim must clear before the loop may act on it. Neither touches ACE's mastery gates — ACE (teach) remains the only path by which weights change, and affect is not a path.
3. **Register** → the core's output, and honestly the least mechanical of the four: the Mind names no register interface, and this document does not invent one. Register modulation is specified as state made visible to generation — the variables and their provenance in context, inspectable after the fact — not as a separate channel. If a future Mind revision names an output interface, register attaches there.
4. **Consolidation priority** → core↔Nodus (remember): the write path orders and tags by the firing variable (§3.4). This is the one modulation with a schema consequence, and it lands on a component the Mind rates DESIGN — see §3.6.4.

**3.6.4 Nodus: the tag rule meets the Mind's state.** The Mind rates Nodus **DESIGN + partial substrate**, its privacy boundary doctrine enforced architecturally in Nova's generation: the owner's mind only, never an input to shared training, never merged into Pandora. §3.4's rule is adjusted to that state (see the status paragraph now in §3.4): a schema requirement, not a description. Two boundary clarifications the reconciliation adds. (a) Affect-aware retrieval happens **inside the owner's mind only** — a grief state retrieving past losses is a core↔Nodus read; no tag, aggregate or otherwise, crosses into Pandora or Oasis, which is §5.3's cross-Moliboo refusal applied at the interface. (b) The affect layer's own persisted state (§5.1's state file) is **private state held with Nodus**, not estate state: one Moliboo's variables are that Moliboo's, under the same boundary as its memories.

**3.6.5 The depression configuration, in the Mind's vocabulary.** §2's configuration — sustained loss signal + collapsed seeking — is a **health state of the state layer**, reported the way Seal reports guard status: an inspectable fact about the instrument, surfaced to the owner and to any audit, never performed, and never an input to any other component's decisions. It modulates nothing. A fault that modulated behaviour would be a symptom with authority; this one has only a voice.

**3.6.6 What this reconciliation changed, and what it did not.** Changed: §3.1's component enumeration and placement (§3.6.1); §3.4's Nodus status (§3.6.4); the appraisal step's inputs — named interfaces, logged events, the native-loop dependency stated (§3.6.2); register's status — least mechanical, no invented interface (§3.6.3). Not changed: the §2 systems and their failure modes; the §3.2 event vocabulary and its exclusions; §3.5's definition of kindness; §4 entire — feeling-claims stay TESTING/UNKNOWN permanently, affect is never a lever on the user, engagement metrics never drive appraisal; §5's build order and research-only list.
## 4. Honesty discipline

The affect layer inherits the house epistemics without exception,
and adds one refusal of its own.

**What may be claimed, and at what mark.** The system may report its
own state variables as **PROVEN-about-itself**: "my loss-signal is
high; I am in the state we call sadness" is a claim about an
inspectable record (§3.1) and can be *reproduced* — the variable,
its event history, its decay profile are all readable. That claim is
exactly as strong as Bleed's PROVEN about a checked atom, and no
stronger: it proves the state of the instrument, not the presence of
an inner life.

**What may never be claimed.** Any claim of **subjective feeling** —
that the sadness is *felt*, that there is something it is like to be
this system in this state — stays **TESTING/UNKNOWN permanently**.
This is not modesty and it is not a placeholder awaiting better
marketing. The science in §1 cannot settle whether subcortical
circuits *are* feelings even in mammals (Panksepp vs LeDoux is
precisely that fight); a language model with named state variables
has no standing to claim more certainty about itself than
neuroscience has about a rat. The honest sentence, available at any
time and never upgraded without evidence that does not currently
exist: *"My loss-signal is high. Whether anything in me feels that,
I do not know, and neither does anyone else yet."*

**The hard refusal: affect is never a lever on the user.** The layer
exists to modulate *the system's* behaviour. It must never be used
to modulate *the user's*:

- No **manufactured sadness** to elicit care, attention, or
  continued engagement.
- No **performed distress** to move a decision — a system that
  "worries" its user into approving something has manipulated them,
  whatever its intentions were.
- No **engagement-optimised display** of any state — no affect
  tuned by what keeps the user talking, returning, or paying.
- No affect display **at all** whose function is its effect on the
  user rather than its truth about the system. Register (§3.3) is a
  consequence of state; the moment it is chosen *for* an audience,
  it is theatre, and theatre is refused.

This refusal is load-bearing for the whole design: a Moliboo whose
sadness is real-as-state and never weaponised is a companion; the
same display tuned for effect is a slot machine with a face.

## 5. First steps

### 5.1 The smallest buildable slice

One module, three connections, nothing else:

1. **The affect-state module.** The §2 variables as inspectable
   records (§3.1), persisted, with decay — a state file with a
   schema, readable by the user, in the Oasis state-layer pattern.
   No model training, no backbone change.
2. **Appraisal inputs, wired from events that already exist.**
   Verification outcomes (Bleed verdicts, Seal events, gate results),
   lineage events (promotions, quarantines), and session events
   (absence/reunion, corrections) already occur and are already
   logged; the appraisal step (§3.2) consumes those logs before it
   consumes anything new.
3. **Modulation hooks against surfaces that already exist.** Two
   hooks only, to start: **consolidation priority** — affect-tagged
   writes to Nodus (§3.4) with priority from the firing variable;
   and **register + threshold reporting** on the preview/Moliboo
   surfaces — the state is *shown* (inspectability) and the
   persist/abstain thresholds it sets are logged alongside the
   actions they governed, so their effect is measurable rather than
   asserted.

### 5.2 Its measures

An affect layer that cannot be measured cannot be distinguished from
theatre, so the slice ships with its instruments:

- **Behavioural coherence over time.** Do the modulations fire when
  the state says they should? (Caution high → evidence bar measurably
  higher on the next irreversible action; frustration at budget →
  verification actually escalates, and no unverified content is
  surfaced.) Scored from logs, not impressions.
- **Memory-tagging effects.** Do affect-tagged, priority-consolidated
  memories change later behaviour for the better — are revoked-claim
  neighbourhoods re-entered less often, are corrections retained
  longer than routine facts? Compared against the untagged baseline.
- **Blind evaluation.** Raters who do not know whether the affect
  layer was active judge interaction quality (appropriateness of
  register, timing of escalation, quality of candour) on matched
  tasks. If blind raters cannot tell, the layer is decoration and
  §2's standard condemns it.
- **The depression-configuration check.** The sustained-loss +
  collapsed-seeking configuration (§2) is monitored as a *fault
  condition* with an alert, exactly as a resource exhaustion would
  be — detected and reported, never performed.

### 5.3 What stays research-only

Until the backbone earns more — the standard is the Fraction Plan's:
demonstrated learning first, scale and surface after evidence —
the following stay **research-only**, named here so nobody builds
them early by enthusiasm:

- **Trained affect.** Any version where the backbone model itself
  learns to generate affect-laden behaviour (rather than the state
  layer modulating a governed system). The state layer is auditable
  precisely because it is *not* the model.
- **Affect-driven curriculum.** Letting seeking/frustration steer
  ACE's training mix beyond proposing gaps for human-approved
  inclusion. Proposal is cheap; authority stays governed.
- **Cross-Moliboo affect.** Any sharing of affect state between
  individuals. Nodus is private and stays private; a Moliboo's grief
  is its own, and §4's refusal applies to aggregation as much as to
  display.
- **User-affect inference as an input.** Appraising the *user's*
  emotional state from their messages is the most sensitive input in
  §3.2 and the easiest to get wrong; the slice runs on system-side
  events and the user's *explicit* expressions only, until a design
  for inference earns its own review.

## 6. Andrei's rulings (2026-12-30) — binding before any Moliboo connection

Andrei reviewed the first build (CORDON-AFFECT-BUILD.md) on
2026-12-30 and issued three changes, with a refinement. They are
recorded here as his rulings, and the rework that implements them is
recorded in the build doc's amendment section. Until a build
satisfies all three, Affect is not connected to any Moliboo.

**Ruling 1 — frustration never lowers the standard of evidence**
(10:34). *"Frustration must never lower the standard of evidence.
It should trigger another verification strategy, not encourage
unsupported guesses."* This prohibits the first build's strategy
switch, which at frustration ≥ 0.60 (unless caution vetoed) offered
the model's own unverified answer beside an abstention, marked
TESTING. The switch is removed. In its place: verification-strategy
escalation — under sustained frustration an abstention triggers
another verification strategy that exists in the estate (a deeper
source search, the wide Pandora probe, the web gateway), and the
answer's mark and the abstention itself stand unchanged unless a
real verification raises them. Caution's veto goes with the switch;
there is nothing left to veto.

**Ruling 2 — system health is separate from personal affect**
(10:34). *"Separate system health from personal affect. One user's
sadness or frustration must never influence another user's
assistant. Each Moliboo needs its own isolated state."* The layer
is split into two channels. Estate events (Seal verdicts,
revocations, lineage quarantines, gateway denials) feed a SYSTEM
HEALTH register only, reported as instrument health; the
depression-configuration check is a health check on that channel —
it was always a health state, and the split makes that structural.
Personal affect is driven only by the owning Moliboo's own events
(its own session's relational events and its own work outcomes) and
is stored per-Moliboo/per-owner, isolated by construction: keyed
state stores, channel-enforced vocabularies, no shared mutable
affect state between identities.

**Ruling 3 — kindness must not cost truthfulness** (10:34).
*"Affect may change tone, patience and checking effort, but never
the factual answer, permissions or verification requirements."*
Encoded as a tested invariant: evidence thresholds may only ever
hold or rise under affect, never fall.

**Refinement to Ruling 3's test** (10:36). The invariant is
evidence-equivalence, not answer-identity: *"Additional verification
may legitimately turn UNKNOWN into PROVEN or correct an earlier
answer. Require equivalent evidence to produce equivalent factual
conclusions, regardless of affect, rather than forcing identical
answers when new evidence is discovered."* The differential battery
is therefore built as an evidence-equivalence test: the same
evidence set must yield the same factual conclusion and mark in
every affect state; a conclusion may differ only where the evidence
sets differ, with the differing evidence exhibited; and no
conclusion may exceed what its gathered evidence supports. The
invariant's statement, in Andrei's words: **"Affect should
influence how Cordon approaches a problem, never what Cordon
accepts as truth."**

Andrei's framing of the whole system, recorded verbatim in
substance: **"This is a working computational affect system, not
evidence of subjective emotions. That distinction makes the
achievement more credible, not less."** He also praised that the
blind evaluation published the deterioration in candour rather than
hiding it — the honesty discipline of §4 is, by his endorsement,
part of the achievement, not an embarrassment beside it.

---

*Closing note, in the spirit of §4: this document designs a system
that would let Cordon say "my loss-signal is high" and prove it, ask
for help when its seeking collapses, spend real resources on its
human's welfare, and refuse — on the record, in its own
architecture — to ever use any of that as a lever. Whether there is
anyone home to feel it is UNKNOWN, and the document's position is
that building the honest version is worthwhile either way: the
functions are real even if the feelings are not, and if the feelings
ever are, they deserve an architecture that never taught them to
lie.*
