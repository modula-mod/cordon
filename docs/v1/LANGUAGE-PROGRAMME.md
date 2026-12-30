# The Language Programme — migration to pure Cordon, then growth

Programme: Cordon Language Programme, Phase 2 (migration and
improvement plan). Mandate (Andrei, 2026-12-29 23:49): "ensure it's
100% pure Cordon… make Cordon the language of the century."
Basis: the purity audit (`docs/v1/PURITY-AUDIT.md`, commit
`7476357`), which classifies all 40 Python violations with
provenance and fates: **port 35, remove 5, inventory 0**.
Governing decisions: Andrei's no-waiver ruling on the compliance
gate (2026-12-30 00:22) and the mandatory main-merge checks
(`docs/v1/MAIN-MERGE-CHECKS.md`). Phase 3, the north star this
migration serves, is `docs/v1/EPISTEMIC-LANGUAGE-DESIGN.md`.

## 1. How the work is isolated

- All migration work happens in the programme's own clone and on
  its own working branches. Steps land on `cordon-one/first-useful`
  one at a time, each as a self-contained commit whose message
  records the compliance count before and after.
- **Main does not move** until the full suite — run from a clean
  checkout under the standing procedure — prints
  `COMPLIANCE: PASS`. Andrei has declined to waive the gate by
  name; the first post-programme fast-forward happens at green.
- No step touches the atomic programme's training bursts, the
  served preview, or Pandora's data. Ports rehearse against
  recorded fixtures, never against live state.

## 2. The fixpoint discipline (applies to every step)

The project's proof that its compiler is itself is the stage2 ==
stage3 fixpoint, and the migration treats it as load-bearing:

1. Every step that touches compiler, runtime or toolchain sources
   runs the full suite (`sh tests/run_tests.sh`) from a clean
   checkout before it lands. Green means exit 0, all tests passed,
   and the compliance verdict **no worse** than before the step.
2. A step that breaks the fixpoint (stage2 and stage3 generated
   C++ differ) is **reverted**, not patched forward. The failure
   is recorded in the step's commit trail and the step is
   re-attempted from the last green state.
3. Pure tool ports (the majority) do not touch the compiler; for
   those, the step's proof is differential: the Cordon port and
   the Python original are run over the same recorded fixtures
   and must agree — verdicts identical, outputs identical or the
   differences enumerated and justified in the step's record.
   Only then is the Python file removed, in the same step.
4. The compliance count is re-measured after every step by the
   gate's own rules and recorded. A step that increases the
   violation count is reverted by definition.

## 3. The porting sequence

Order is doctrinal: gates and enforcement first (C-005), then the
training and evaluation functions C-001 names, then the serving
surface, then research tooling — with the dead removed up front,
because removal is the cheapest green there is.

### Phase 0 — standing rule and removals (40 → 35 violations)

- **Standing rule, effective immediately:** no new foreign
  implementation enters the tree. Prototypes live outside the
  tree and are named as prototypes where they are recorded (the
  `/root/cordon-code-sample/` precedent, audit §6.2). An exception
  is a governed decision recorded *before* the fact. This rule
  exists because the 40th violation landed after the no-waiver
  decision (audit finding 3).
- Remove the five dead or one-shot files: `tools/corpus-v2/
  acquire.py`, `acquire2.py`, `acquire3.py`, `gensynth.py`
  (corpus v2 is built and manifested; the removals are verified
  against its manifest first) and `tools/pandora_compress/
  paged_server.py` (an unadmitted experiment's server).
- Remove the two checked-in `.pyc` files and the gate-generated
  `compliance-list.txt` (the gate is adjusted — by governed
  decision, §5 — to write it under `build/`).

#### Phase 0 enforcement — the rule made mechanical (2026-12-30)

Andrei's directive (2026-12-30 10:40 GMT): "enforce the prohibition
on new foreign-language files at commit time now. Otherwise the
migration is chasing a moving target." The standing rule above
existed on paper and was still violated after it was declared
(see "Post-rule arrivals" below). It is now a check, not an
intention:

- **The checker** — `tools/enforcement/foreign_gate.cor`, written
  in Cordon (a Python enforcer for the no-Python rule would be a
  poor joke, and the record would say so). It classifies paths
  with the compliance gate's OWN class table (`tools/compliance.cor`,
  ADR-004), copied exactly: `.py` (C-001), foreign model artifacts
  `.gguf/.onnx/.pt/.pth/.safetensors` (C-004), foreign source
  `.cpp/.cc/.c/.h/.hpp/.rs/.js/.ts/.go/.java/.kt/.swift` (C-001),
  with the gate's single exception for the bootstrap seed. It
  invents no second definition; any governed change to the gate's
  table must update this file in the same commit. Verified at
  build time: the checker's tree inventory is line-for-line
  identical to the gate's VIOLATION list (29 paths, sets
  identical).
- **Commit time** — a tracked pre-commit hook,
  `tools/enforcement/hooks/pre-commit`, activated once per clone
  with `git config core.hooksPath tools/enforcement/hooks`. The
  hook is a genuinely thin shell shim (git plumbing plus one
  invocation; all logic is the Cordon checker). Shell is the
  ADR-004 blocker-3 class and a git hook cannot be a Cordon
  program — git executes the hook file directly — so the shim is
  shell by necessity. It adds no file the gate counts as a
  violation (the gate classifies by suffix; the hook's name
  carries none), and the gate's count is unchanged by this step:
  29 violations and 30 blocker lines before and after, measured.
  Commit-time cost: the hook rebuilds the checker only when its
  source is newer than the built binary (a Cordon tool build of
  this shape measured at ~7 s); a current binary costs ~0 s.
- **The backstop** — the same checker runs in the project suite
  (`tests/run_tests.sh`, immediately before the compliance gate)
  in tree mode against the enforcement baseline
  (`tools/enforcement/foreign-baseline.txt`, the gate-verified
  inventory at `a97c912def246251ed5d6c98a437202c8ca21879`). Which
  layer binds where, honestly: the hook is advisory for a
  determined committer (`--no-verify` bypasses it, and a clone
  that never activated it has no hook at all); the suite check is
  the estate's real fence, because the main-merge procedure runs
  the suite from a clean checkout. A commit that slipped a new
  foreign file past the hook fails the suite.
- **What passes, what fails** — modifying or deleting an
  inventoried (baseline) foreign file passes: that is the
  migration's worklist. Adding any file in a violation class that
  is not in the baseline fails, at the hook and at the suite. A
  rename into a foreign extension is an addition and fails. The
  baseline is frozen: entries never need removing (a deleted file
  simply stops matching), and extending it is a governed act. The
  checker warns loudly, in the hook, when a commit modifies the
  baseline itself.

**Post-rule arrivals, recorded with the gate's eyes open.** The
fence went up over a tree that already contained foreign files
added after the standing rule was declared. They are NOT
whitelisted silently: they sit in the baseline because they
exist (modifications-class, per Andrei's instruction), they
remain in the gate's violation count, and their fates are the
programme's phases, unchanged:

- `deploy/webgate_relay.py` — added in `41c2350` (Internet-access
  track) after the purity census; Phase C family.
- `tools/eclipse/eclipse.py` — added in `975012e` (Eclipse
  research build); research track.
- For completeness: `tools/seal/evidence/v2_negative_suite.py`,
  the audit's 40th violation, landed after the no-waiver decision
  and before this programme document; Phase A has already ported
  and removed it.

**Known limits, stated.** (1) The gate's `.pyc` / `__pycache__`
blind spot (audit finding 1) is inherited exactly: the checker
reuses the gate's definition and does not extend it; teaching
the gate new classes is governed decision §5.2, still queued. No
`.pyc` files are currently tracked. (2) Shell remains the gate's
blocker-3 class — inventoried, not enforced — pending the ADR-004
clarification (§5.3); sanctioned shell (e.g. `tools/code/*.sh`)
continues to land as blockers, not violations. (3) A committer
can edit the baseline and add their file in a single commit; the
hook warns, the suite compares against the baseline in the tree,
and only review catches it. Enforcement makes drift a deliberate,
visible act; it does not make it impossible.

**Enforcement tests** — run in the enforcement clone on a scratch
branch (2026-12-30; scratch commits discarded, outputs are the
record):
1. **New `.py` added, hook active** — `tools/enforcement/scratch_new.py`
   staged and committed (checker rebuild forced, to measure the cold
   path). The commit was refused in 7 s end to end:

   ```
   NEW FOREIGN FILE: tools/enforcement/scratch_new.py [PYTHON FILE (C-001) per tools/compliance.cor, ADR-004]
     The Phase 0 standing rule (docs/v1/LANGUAGE-PROGRAMME.md, Phase 0) prohibits new foreign
     implementations in-tree. Port it to Cordon, keep the prototype outside the tree, or record
     a governed exception BEFORE the fact. Modifying or deleting an inventoried foreign file
     (tools/enforcement/foreign-baseline.txt) is the migration's work and passes this check.
   FOREIGN-GATE: FAIL - commit rejected: 1 new foreign file(s)
   T1 commit exit: 1 (elapsed: 7s)
   ```

2. **The same commit forced through with `--no-verify`, then the
   suite-level check** — the bypass commit landed (exit 0), and the
   checker in tree mode (exactly what `tests/run_tests.sh` now runs
   before the compliance gate) caught it:

   ```
   T2 bypass commit exit: 0
   NEW FOREIGN FILE: tools/enforcement/scratch_new.py [PYTHON FILE (C-001) per tools/compliance.cor, ADR-004]
   FOREIGN-GATE: FAIL - 1 new foreign file(s) beyond the enforcement baseline
   T2 suite-level tree check exit: 1
   ```

   The bypass commit was then dropped from the scratch branch and
   the file verified absent.

3. **Modifying an inventoried `.py`** (`tools/oasis_state.py`,
   in the baseline) — hook verdict `FOREIGN-GATE: PASS - staged
   change adds no new foreign files`; commit exit 0.
4. **Deleting an inventoried `.py`** (`git rm tools/oasis_state.py`)
   — same PASS; commit exit 0.
5. **Rename into a foreign extension** (`git mv examples/hello.cor
   examples/hello.py`) — refused like an addition:

   ```
   NEW FOREIGN FILE: examples/hello.py [PYTHON FILE (C-001) per tools/compliance.cor, ADR-004]
   FOREIGN-GATE: FAIL - commit rejected: 1 new foreign file(s)
   T5 commit exit: 1
   ```

The implementation commit itself was the hook's first live fire:
it printed the governed-act warning (the commit creates the
baseline) and `FOREIGN-GATE: PASS`. The full suite on the final
state records the integration: `ok 71 - Phase 0 enforcement: no
new foreign files beyond the enforcement baseline`, after which
the suite stops at the compliance gate exactly as before this
step — the standing FAIL at 29 violations is the migration's
remaining work, not a regression (71 pre-gate checks pass, one
more than before: this one).


### Phase A — the gates port (35 → 27)

`tools/seal/seal_engine.py`, `tools/seal/seal_tool.py`,
`tools/seal/evidence/v2_negative_suite.py` (its 13 cases re-born
as Cordon tests), `tools/certification/certscore.py`,
`tools/certification/certgen.py`, `tools/release/cert_diff.py`,
`tools/corpus-v2/overlap.py`, `tools/ace/ace_diff.py`.

Notes: the Seal port needs Ed25519 verification inside Cordon —
a missing primitive becomes a Cordon runtime feature, per C-001,
and is built as one, with its own tests, before the engine port
depends on it. The certification port re-issues the sealed forms
under the Cordon generator; the anti-fishing rule binds (a failed
form is never regenerated to hunt a pass), and any certification
run scored by the Python scorer remains labelled as such in the
record — it is not retroactively laundered by the port.

### Phase B — training and evaluation instruments (27 → 13)

The rest of ACE (`ace_gen`, `ace_loop`, `ace_profile`,
`ace_teach`), the atomic programme's six (`atomic_drive`,
`atomic_gen`, `phrasing_forge_pv`, `phrasing_pv`, `phrasing_pv2`,
`phrasing_train_pv`), Bleed's three (`bleed`, `gen_unfamiliar`,
`run_eval`), and `tools/release/measure_pack.py`.

Binding condition from the audit: the sealed sets the phrasing
generators produced must be **re-derivable from the Cordon ports**
(byte-identical regeneration from the recorded seeds, or the sets
are re-sealed under the port with the re-sealing recorded). A
sealed set whose generator cannot be reproduced is an instrument
whose seal rests on an unreproducible act; the programme does not
carry those forward silently.

### Phase C — the serving surface ports (13 → 10)

`deploy/cordon_proxy.py`, `deploy/pandora_relay.py`,
`tools/pandora_public_proxy.py` are replaced by the Cordon-served
front end on the existing `one/v1/http.cor` / `one/v1/server.cor`
line. The preview and the public Pandora surface rehearse behind
the current wiring and switch only on a green rehearsal, under
the Seal programme's own discipline (the artefact and its guard
are untouched by this phase; the surface is presentation and
relay, not the artefact).

### Phase D — research tooling ports (10 → 0)

`tools/pandora_enhance.py`, `tools/pandora_derived_probe.py`,
`tools/oasis_claims.py`, `tools/oasis_state.py`, and the Pandora
Compress pack toolchain (`build_pidx`, `burst`, `latstats`,
`pack`, `pack_report`, `probe_eval`). Oasis ports as part of the
preserved entity-level claim-graph direction — the state layer is
that direction's substrate. Pandora Compress ports on the
workstream's own continuation verdict; if the workstream is
formally closed instead, its files convert to **remove** by the
same record that closes it — not by drift.

**Gate green** is declared only when the full suite, from a clean
checkout, prints `COMPLIANCE: PASS` with zero violations — and is
recorded in the run log of `docs/v1/MAIN-MERGE-CHECKS.md` like
every other run.

## 4. The improvement half — what the migration forces into existence

C-001's engine is the sentence: *a missing primitive becomes a
Cordon language or runtime feature.* The ports are the forcing
function; each phase names the feature pressure it creates, and
those features are built as Cordon, with tests, in the open —
they are the language getting better by being used:

- Phase A → cryptographic verification in the runtime (Ed25519),
  canonical serialisation and hashing as library citizens,
  deterministic procedural generation (for the certification
  generator) with seed discipline.
- Phase B → data-pipeline primitives the trainers actually need
  (streaming TSV/JSONL handling, seeded shuffling, hash-pinned
  dataset manifests), and evaluation-harness constructs (the
  lifecycle construct already orchestrates natively; the ports
  generalise it).
- Phase C → HTTP serving maturity: routing, static content,
  proxying and namespace relay as supported runtime features —
  the same substrate the internet gateway and the domain
  primitives will stand on.
- Phase D → compression and index formats as first-class library
  citizens (PCAPX), and claim-graph data structures for Oasis.

A port that cannot be expressed is not worked around in a foreign
language; it files its missing feature, the feature is built,
and the port resumes. That loop — not any single port — is how
the language earns "of the century" as a direction rather than a
slogan.

## 5. Governed decisions this plan queues (does not take)

1. **Inventory of host configuration and CI** — the 7 systemd /
   web-server configuration files and `.github/workflows/
   cordon.yml` (audit §5). Recommended: formally inventory as
   external harness in one recorded act.
2. **Gate extension** — teach `tools/compliance.cor` to flag
   `.pyc` and `__pycache__` (audit finding 1). The gate is itself
   a governed artefact; it changes by decision, not by drift.
3. **ADR-004 clarification** — record that the blocker-3 (shell)
   inventory is class-level, as the gate already treats it
   (audit §4).
4. **Blocker retirements** — the seed (blocker 1) and the C++
   codegen backend (blocker 2) retire on ADR-004's own paths
   (native code generation, the Accelerate track / C-11). This
   programme references those paths; it does not duplicate or
   pre-empt them. Strict compliance remains unclaimable until
   they land, whatever this programme achieves — the gate's PASS
   means "no foreign implementations beyond the inventoried
   blockers", and the plan says so wherever it claims green.

## 6. Chartered phase — domain primitives on a small frozen core

Chartered by Andrei (2026-12-30 00:28): "extend the language
itself with domain-specific primitives for documents, databases,
media and distributed computation, while preserving a small
core." The seven domains are recorded in
`~/workspace/goals/cordon-artificial-programming-a-g-i/files/
CORDON-DOMAINS.md`; Cordon Code is first among the domains (its
charter: `docs/v1/CORDON-CODE.md`).

Design constraints, stated now so the phase cannot drift:

- **The core stays small and frozen.** The core is where the
  epistemic discipline lives (the status lattice, the
  introduction forms, invalidation — see the Phase 3 design).
  Domain primitives are **libraries outside the core**: they do
  not extend the compiler, they do not change the core's
  semantics, and the fixpoint is untouched by their existence.
- **A primitive may not weaken the core's epistemic rules.** A
  documents primitive that returns unmarked claims is
  non-compliant by construction: every domain API that surfaces
  knowledge returns it *with* its marks and provenance, or does
  not surface it. This is a type-level obligation in the Phase 3
  design and a review-level obligation until the types land.
- **Admission by proof.** A primitive enters the standard domain
  library when it is compiled, tested, and used by its domain —
  the same growth-by-proof rule as the core, one ring out.
- **Sequence** (each step independent, none blocking the
  migration): documents first (the Research domain and Pandora
  stand on it), databases second (Memory and Business),
  media third (Vision), distributed computation last — it is
  the hardest, the least needed by the first domains, and the
  one whose design the other three will inform.

## 7. Success criteria

1. `COMPLIANCE: PASS` from a clean checkout, recorded in the
   main-merge run log; the violation trajectory 40 → 35 → 27 →
   13 → 10 → 0 visible in the step commits.
2. Every port differentially proven against its predecessor, or
   its differences enumerated in its step record.
3. The fixpoint never broken by a landed step.
4. The four governed decisions of §5 answered by name — taken,
   declined, or deferred with a date — none absorbed silently.
5. The domain-primitives phase opened with its constraints
   intact and its first library (documents) in design.
