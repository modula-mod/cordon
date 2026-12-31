# Main-merge checks — mandatory list, retro-check of main at 4631a02, standing procedure

Rule (Andrei, 2026-12-29 23:45 GMT): for the cordon repo, the exact
integrated compiler and compliance checks are MANDATORY before merging
to main — no fast-forward of main without a green (or explicitly
Andrei-waived) run of the project's own check list.

The first fast-forward of main (2026-12-29 23:43, main = 4631a02, the
Cordon Bleed v1 commit) preceded the rule. This document records the
retroactive check run against that tip and the standing procedure for
every future fast-forward.

## 1. The mandatory pre-merge check list (the project's own commands)

One integrated suite, defined by the project itself
(README.md: "sh tests/run_tests.sh — the full conformance suite
(122 tests)"):

    sh tests/run_tests.sh

run from a clean checkout of the candidate tip. The suite is fail-fast
(set -e; first failure aborts the run) and integrates, in order:

- Bootstrap build from nothing: sh bootstrap/build.sh — builds the
  frozen C++ seed, compiles the merged compiler (stage1), compiles
  itself (stage2), compiles itself again (stage3), and verifies the
  FIXPOINT (stage2 and stage3 generated C++ byte-identical).
- Compiler checks: positive checks of examples and of the merged
  compiler/runtime sources; negative checks (each bad program must be
  rejected with its named diagnostic); exact example outputs.
- Runtime and training proofs (Phases C–F): tensor gradchecks, AdamW /
  SGD, XOR, Phase D training and bit-identical checkpoint resume,
  Phase E kernels and int8 bounds, Phase F / govern v3 signed
  governance (keyed promotion, byte-swap and forged-baseline attacks,
  rollback), dataset-isolation refusals, integrity proofs,
  certification and foundation harness checks.
- THE COMPLIANCE GATE (tests/run_tests.sh lines 441–448; ADR-004,
  mission C-02), built and run by the suite itself:

      ./build/cordon build runtime/tensor.cor runtime/lm.cor tools/compliance.cor -o /tmp/cordon-compliance
      (cd <repo root> && /tmp/cordon-compliance)

  The gate passes only on the verdict line "COMPLIANCE: PASS", which
  tools/compliance.cor defines as: no foreign implementations beyond
  the inventoried ADR-004 migration blockers. The inventoried blockers
  (bootstrap seed, C++ code-generation backend, shell orchestration,
  demo surface) are printed as BLOCKER lines on every run — visible,
  never silent — and do NOT fail the gate. Any uninventoried foreign
  implementation (any .py file; any foreign source outside the single
  inventoried seed; any foreign model artefact) is a VIOLATION and
  fails the gate: "COMPLIANCE: FAIL ... release blocked (ADR-004)".
  Strict Cordon-Only compliance itself remains unclaimable while the
  four ADR-004 migration blockers stand; the gate enforces "no NEW
  foreign implementations", which is the project's own current bar.

Green means: exit code 0, the final line "ALL 122 TESTS PASSED"
(count as printed by the suite at the candidate tip), and
"COMPLIANCE: PASS" in the compliance log.

## 2. Retro-check against main tip 4631a02 (2026-12-29/30)

Run: clean clone of modula-mod/cordon at 4631a02 in
/root/cordon-maincheck on the VPS, 2026-12-29 ~23:47 to 2026-12-30
~00:20 GMT. Contention, stated plainly: the official run executed
under "modula-agent-run nice -n 10" while the atomic programme's
training burst pv-l1-a2 owned the box's heavy compute (load ~14);
checks were niced, never raised the memory guard, and no burst was
disturbed. Logs: suite-main-4631a02.log (official) and
suite-diag-4631a02.log (diagnostic, see below) in that clone.

Per-check verdicts:

1. Bootstrap build + fixpoint — PASS.
   "FIXPOINT OK: stage2 and stage3 generated identical C++";
   stage2 C++ sha256 = stage3 C++ sha256 =
   ee3aa676d098f7e644dcf25de4fb2e39f499e13bcee3f5d551f108907f5be316.
2. Compiler, runtime, governance, isolation and integrity checks up
   to the compliance gate — PASS (checks 1–67 of the suite, ending at
   "MISSION-02 Extension: intelligence integrity", 46 checks).
3. Compliance gate (ADR-004) — **FAIL**.
   Verdict line: "COMPLIANCE: FAIL - 39 violation(s); release blocked
   (ADR-004)". All 39 violations are "PYTHON FILE (C-001)":

   - deploy/: cordon_proxy.py, pandora_relay.py (2)
   - tools/ace/: ace_diff.py, ace_gen.py, ace_loop.py, ace_profile.py,
     ace_teach.py (5)
   - tools/atomic/: atomic_drive.py, atomic_gen.py,
     phrasing_forge_pv.py, phrasing_pv.py, phrasing_pv2.py,
     phrasing_train_pv.py (6)
   - tools/bleed/: bleed.py, gen_unfamiliar.py, run_eval.py (3)
   - tools/certification/: certgen.py, certscore.py (2)
   - tools/corpus-v2/: acquire.py, acquire2.py, acquire3.py,
     gensynth.py, overlap.py (5)
   - tools/: oasis_claims.py, oasis_state.py,
     pandora_derived_probe.py, pandora_enhance.py,
     pandora_public_proxy.py (5)
   - tools/pandora_compress/: build_pidx.py, burst.py, latstats.py,
     pack.py, pack_report.py, paged_server.py, probe_eval.py (7)
   - tools/release/: cert_diff.py, measure_pack.py (2)
   - tools/seal/: seal_engine.py, seal_tool.py (2)

   Provenance: every one of the 39 files entered the tree on
   2026-12-29, added by the day's programme tracks (certification
   instruments 5960678, ACE e14a886, Oasis cac75c4, Bleed 2aca71b,
   Seal 70d8a6f, release pipeline 2ece55a, deploy proxies e351213,
   and siblings). None is inventoried in tools/compliance.cor, so the
   gate has been red since the first of them landed. The same run
   printed 22 BLOCKER lines for the inventoried ADR-004 migration
   blockers — reported as designed; blockers are not failures.
4. Remainder of the suite (checks after the gate) — measured with a
   clearly labelled DIAGNOSTIC variant: a copy of run_tests.sh with
   ONLY the compliance-gate block removed, run the same night under
   the same contention rules. This variant is NOT the official check
   and proves nothing about the gate. Result: "ALL 121 TESTS PASSED"
   — i.e. the full suite surface is 122 checks, and every check other
   than the compliance gate passes at this tip.

OVERALL VERDICT for main at 4631a02: **NOT GREEN** under the 23:45
rule. Main's state is known-bad in exactly one respect: the
Cordon-Only compliance gate (39 uninventoried Python tools). The
compiler itself — build, fixpoint, and all 121 other checks — is
fully green at this tip. No failure was repaired in this task; the
compliance failure is reported, per the rule's purpose.

What would make this tip green (a governed decision, not a clerical
fix): each Python tool must be ported to Cordon, removed, or formally
inventoried as a migration blocker in tools/compliance.cor / ADR-004
by decision of the doctrine owner. Extending the inventory silently
would defeat the gate's purpose; this document takes no position on
which files deserve which outcome.

## 3. Standing procedure for every future fast-forward of main

1. Take the candidate tip in a clean clone (never a track's working
   directory).
2. Run the mandatory list: sh tests/run_tests.sh — bounded, inside
   modula-agent-run, niced around other work on the box; state any
   contention in the run record.
3. Green = exit 0 AND "ALL <n> TESTS PASSED" AND "COMPLIANCE: PASS".
   Anything else is not green.
4. Not green → NO fast-forward, unless Andrei explicitly waives the
   named failing check; the waiver (which check, whose word, when)
   is recorded in the merge record and in this document's run log.
5. Append the run to the log below: date, candidate tip, suite
   verdict, compliance verdict, log location, waiver if any.

## 4. Run log

- 2026-12-29/30 — main tip 4631a02 (retro-check; the fast-forward
  preceded the rule). Suite: FAIL at the compliance gate after 67
  passes; diagnostic variant: 121/121 remaining checks pass.
  Compliance: FAIL, 39 C-001 Python violations (list in section 2).
  Fixpoint sha256 ee3aa676d098f7e644dcf25de4fb2e39f499e13bcee3f5d551f108907f5be316.
  Logs: /root/cordon-maincheck/suite-main-4631a02.log,
  /root/cordon-maincheck/suite-diag-4631a02.log.
- 2026-12-31 — candidate tip f025f82 (fix/pandora-client-atom:
  PandoraHit.atom field restored in tools/pandora_client.cor, three
  hunks from the cordon-one/first-useful reference; suite gains a
  tests/v1_eval.cor harness build check). Suite: ALL 131 TESTS
  PASSED (exit 0), including the new harness-build check (ok 99) and
  the compliance gate (ok 76). Compliance standalone:
  COMPLIANCE: PASS - no foreign implementations beyond 29
  inventoried migration blocker(s). v1_eval build on the fixed tree
  PASS; the same bundle with the pre-fix client FAILS with
  "struct PandoraHit has no member named atom" (the defect class
  the new check exists to catch). Fast-forwarded: main
  89bb165 -> f025f82. Logs: /root/cordon-diagnosis/runs/
  suite-mainfix.log. Run under modula-agent-run nice -n 10
  alongside mission wave-2 dump/eval work; contention noted.
