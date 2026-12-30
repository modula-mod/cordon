# Cordon Mind — architecture of one intelligence

Status: DESIGN + first neuron-level evidence, 2026-12-30 (Mind track).
Identity (Andrei, 2026-12-30 00:19): *a Cordon-native intelligence that
can write, execute and verify Cordon programs, with transparent evidence
and user-owned memory.* This document composes that mind from the parts
that exist, and is honest about which are real, which are prototypes,
and which are designs.

## The components and their state

| Part | Role in the mind | State (2026-12-30) |
|---|---|---|
| Neural core | Operations + language: the 19.69M model (V=768, L=6, D=512, H=8, MLP=1408, W=128; alternating gated delta-rule recurrent and sliding-window attention layers) | REAL, immature: V1 strict battery neural 1/50; atomic programme teaching operations one at a time (place value 54/60 unseen operands, 6/60 unfamiliar phrasing) |
| ACE | The teacher: profiler, verified curriculum generator, mastery-gated bursts, lineage governor | REAL, proven as an instrument (exposed fit-without-learning twice) |
| Pandora | Verified long-term knowledge: 106 sources, 102,751 atoms, source-bound | REAL, live; retrieval quality measured (44/56 v2 probes, perfect abstention) |
| Oasis | Knowledge organisation: motion, reconciliation, domain packs | PROTOTYPE: v1 proved safe unattended organisation, not better retrieval; OFF the serving path by ruling |
| Nodus | Private memory: the user's own, never merged into shared knowledge | DESIGN + partial substrate (episodic memory structures exist in the inference core); privacy boundary is doctrine, enforced architecturally in Nova generation |
| AKI | Execution and proof: runs programmes, executes arithmetic, produces verdicts | REAL as tools (compiler, executors, verifiers); the mind's access to it is via tool lanes, not yet a native loop |
| Bleed | The conscience: every claim marked PROVEN / TESTING / CONTRADICTED / UNKNOWN, evidence reproducible | PROTOTYPE PROVEN on tractable classes (62/62 unfamiliar claims, false-PROVEN 0); not yet wired into generation |
| Seal | Guarded identity: signed guardrails bound to the artefact, enforced at serving | REAL for artefact authorisation (v2 boundary proven live, label lifted 2026-12-30 for that scope); the preview itself remains a RESEARCH PREVIEW |
| Nova | Individual development: a child per Moliboo — parent backbone preserved byte-identical, identity + private memory + zero-init trainable adapters (141,312 params, 0.72%) | PROTOTYPE PROVEN at birth (identity of behaviour verified); growth path (adapter-only bursts) designed, not yet exercised |

## The interfaces (named, so they can be built and tested)

- **core <-> AKI (execute):** the core emits a programme or an
  arithmetic claim; AKI executes it and returns a verdict + evidence.
  Exists today as the tool-assisted lane (18/50 vs 1/50 neural) — the
  single largest measured capability gap in the system, and therefore
  the highest-value interface to make native.
- **core <-> Pandora (recall):** a query returns atoms WITH provenance
  (source, hash). A citation proves what a source SAYS, not that the
  source is right (Andrei, 2026-12-30) — recall feeds TESTING claims;
  only verification promotes them.
- **core <-> Nodus (remember):** private episodic memory, read/write
  for the owner's mind only. Never an input to shared training, never
  merged into Pandora. (Nova's generator has no code path to it —
  the boundary is architectural, not promissory.)
- **Bleed (mark):** sits on every output claim and, in the target
  design, on every internal claim the core uses as a premise. A TESTING
  claim cannot parent a PROVEN one — in generation exactly as in the
  checkpoint lineage.
- **Seal (guard):** binds the artefact's identity, measured status and
  guardrails; the serving path verifies before it loads, and loads
  only the verified bytes.
- **ACE (teach):** the only path by which the core's weights change:
  verified data, bounded bursts, mastery gates, lineage governance.
- **Nova (individuate):** freezes a verified backbone and grows a
  person on adapters + private memory. Uniqueness from development,
  never from damage (Andrei, 2026-12-29).

## The Cordon-native loop (the identity, made mechanical)

```
   write Cordon -> compile (validity) -> execute (AKI) -> verify
        ^              |                     |              |
        |              v                     v              v
   learn from     compiler proves      verdict +      Bleed marks the
   the verdict    VALIDITY, not        evidence       claim; Seal-bound
   (ACE burst,    CORRECTNESS —        (reproducible) status travels
   gated)         behaviour is
                  established by
                  INDEPENDENT tests
```

Andrei's rulings that bound this loop (2026-12-30): the compiler proves
validity, not correctness; a model must never earn a pass from tests it
generated itself — judging tests are independent of the generator, and
a suite that cannot catch mutants approves nothing; human approval is
the final release authority (Cordon Code charter). The loop's first
home is Cordon Code: read the real codebase, propose patches, compile,
produce independent evidence.

## What the loop requires that the components do not yet have

1. **A core that can write Cordon at all.** Today's core transfers on
   trained code shapes (15/15) and some unseen shapes (8/16) in the
   gate's small code family — that is pattern completion, not authorship.
   The atomic programme (operations -> composition) is the road; the
   code family must be re-measured at every stage so the climb is
   visible.
2. **Native tool use in the generation path.** The execute/verify lanes
   exist beside the model, not inside its decoding. Wiring Bleed's
   check-first pass and AKI calls into generation (with the marks
   visible in the output) is specified in CORDON-BLEED.md and unbuilt.
3. **A working-memory state that persists across a task.** The core's
   recurrent state is per-sequence; a mind that writes, runs, reads a
   verdict and revises needs the verdict INSIDE its context and a
   memory (Nodus) that survives the session. Substrate exists; the
   composition does not.
4. **Representation evidence before architecture change.** Whether the
   core's difficulty with operations is representational (how numbers
   and symbols are tokenised), capacity (state size), or purely
   curricular is an empirical question — see NEURON-PROBES.md and
   REPRESENTATION-EXPERIMENTS.md. The core changes when the evidence
   names the change, per Andrei's rule.
5. **Epistemic types in the language the mind writes.**
   (Language programme Phase 3: PROVEN enters only through verified
   proof steps, is bound to its scope and evidence version, and is
   invalidated by a changed premise or a revoked proof.) A mind whose
   native language refuses to let it spend unverified claims is the
   long-term form of Bleed.

## Neuron-level evidence (Workstream 1)

See docs/v1/NEURON-PROBES.md for the full probe record. Summary:
the one operation the model demonstrably learned (place value) is
implemented as a **distributed, format-bound pair code**, not a
factorised place variable. After the burst, the (tens, ones) pair is
jointly decodable at 0.89-0.98 in early/mid layers at the number's
last token, while the tens digit as an independent variable is no
more readable than before (0.20-0.28 vs chance 0.111) and no
place-selective units appeared (tens-selective units per layer fell,
23->12 at L1; ones information spread to ~all 512 units). The
decision position holds a format-conditioned readout: the asked digit
decodes at 0.97-1.00, the unasked at 0.13-0.22. In weight space the
burst re-aimed the whole stack — tied embeddings most (rel delta
0.468), output projections next (wo, w2), RMS gains almost not at
all. Numbers are already digit-per-token (no multi-digit tokens
exist in BPE-768), so place is composed by state, not notation.
This is the measured explanation of 54/60 trained-format vs 6/60
rephrased performance, and it is why REPRESENTATION-EXPERIMENTS.md
tests explicit place markers next.

## The honest one-paragraph version

The mind is currently a small neural core with excellent institutions
around it: a strict teacher (ACE), a verified library (Pandora), a
conscience (Bleed), a guarded identity (Seal), a way to have children
without damaging them (Nova), and a doctrine that refuses to call any
of it more than it is. The institutions are ahead of the intellect.
The atomic programme is closing that gap one operation at a time, and
this track's job is to make sure that when the core changes — size,
representation, architecture — it changes because neuron-level and
behavioural evidence named the change, not because scale was easier
than teaching.

## Addendum (2026-12-30): the affect state layer

CORDON-AFFECT.md designs an **affect state layer** — named, inspectable state variables (seeking, loss, care, caution, frustration, play, baseline), a bounded appraisal step over a fixed event vocabulary, and four modulation points. Reconciled against this document (CORDON-AFFECT.md §3.6), its place in the picture above is:

- **Not a component and not an interface.** The component table gains one row, of a different kind: *Affect — cross-cutting state layer: appraises events from the existing interfaces; modulates attention, persist/abstain thresholds, register, and consolidation priority — DESIGN, research-only (CORDON-AFFECT.md); nothing built.*
- **Appraisal sits at the head of the loop.** Each write → compile → execute → verify → learn iteration runs under the state the previous iteration's events produced. Its inputs are the logged events of the interfaces above — Bleed verdicts, AKI outcomes, ACE lineage events, Seal revocations, session events — and, by construction, nothing else: engagement metrics and session length arrive over no interface and are not events.
- **Two requirements land on existing entries.** The core↔Nodus (remember) interface carries a schema requirement: every write bears the affect state at writing time (the tag present from the first memory, per CORDON-AFFECT.md §3.4 as reconciled). And the layer's own state is private state held with Nodus — never shared, never merged, per the remember boundary.
- **Honesty rules, restated because they bound the design:** the layer's variables are reportable as facts about the instrument; any claim of subjective feeling stays TESTING/UNKNOWN permanently; affect modulates the system's behaviour only, never the user's — no manufactured state, no performed distress, no engagement-optimised display.
