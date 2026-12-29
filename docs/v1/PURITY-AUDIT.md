# Purity Audit — the Cordon-Only Doctrine vs the tree as it stands

*Cordon Language programme, Phase 1. Audited tree: branch
`cordon-one/first-useful` at `aae6e4a` (2026-12-29), plus the live
tooling paths on the VPS (`/srv/cordon-one`, `/srv/cordon-chat`, the
Pandora service tree). Governing documents: ADR-004 (the Cordon-Only
Doctrine, clauses C-001..C-007) and `tools/compliance.cor`, the
Cordon-authored compliance gate.*

## Headline — stated plainly

ADR-004's compliance inventory (2026-12-26) recorded: *"All
intelligence implementation … is authored in Cordon (.cor). Zero
Python in the repo."* **That statement is no longer true.** The tree
now carries **39 Python files**, including implementations of
functions the doctrine names explicitly — governance (Seal),
evaluation (certification scoring, release measurement), training
orchestration (the ACE loop) and claim verification (Bleed). This
is not inference: the compliance gate was **run** against this
tree during the audit (binary built from `tools/compliance.cor`
at this tip). Its verdict, verbatim: `COMPLIANCE: FAIL - 39
violation(s); release blocked (ADR-004)`, exit 1 — 39 C-001
Python violations, 23 registered blockers, 815 files inventoried
against 248 Cordon sources. Under Andrei's 23:45 rule (compiler +
compliance checks mandatory before merging to main), **the
current branch tip cannot merge to main**. The doctrine clauses
behind the gate, from the source spec: C-001 (every component of
language, training, evaluation, inference, optimisation and
governance in Cordon — "no Python … anywhere in the stack"),
C-003 (pipelines entirely Cordon), C-004 (dataset creation,
conversion and validation tooling in Cordon), C-005 (tests,
evaluation suites, governance checks and orchestration
Cordon-authored; shell permitted only for bootstrap-class
operations — build invocation, process start — never logic),
C-007/C-007b (permissible outputs are machine code and
instruction streams; intermediate representations in other
languages are exceptions requiring a migration path; training
state, checkpointing and evaluation serialisation Cordon-native).

The direction since ADR-004 is backwards on two of its four
registered blockers and has added two new blocker classes. None of
this is hidden — every file below is inventoried — but the doctrine
is unambiguous that inventoried is not the same as approved, and
strict compliance remains **not claimable** (ADR-004's own position,
now further from reach than when it was written).

## Census (tracked files, branch tip)

| Kind | Count | Note |
|---|---|---|
| `.cor` (Cordon source) | 248 | the language's own estate |
| `.py` | **39** | every one a C-001 violation per the gate |
| `.sh` | **21** | ADR-004 blocker 3 class |
| `.cpp` | 1 | `bootstrap/seed.cpp` — ADR-004 blocker 1 |
| `.pyc` | 2 | committed compiled Python (see gate gaps) |
| foreign model artefacts | 0 | C-004 holds — no imported weights |

## ADR-004 blocker register — status with evidence

1. **`bootstrap/seed.cpp` (frozen C++ bootstrap) — UNCHANGED.**
   Still the trusted bootstrap path; no Cordon-authored bootstrap
   chain exists yet. Migration target unchanged (shrink to
   audit-only as native codegen lands).
2. **C++ code generation — UNCHANGED.** `compiler/cordon.cor`
   still emits a `.cpp` intermediate (line 2858: `cpp_path =
   out_path + ".cpp"`) and invokes a C++20 toolchain (line 2867:
   `g++ -std=c++20 -O3 -march=native …`). No direct native emission
   exists. This remains the deepest blocker: every Cordon program,
   including the compiler itself, currently reaches the machine
   through a foreign language.
3. **Shell orchestration — WORSE.** ADR-004 named two files
   (`tests/run_tests.sh`, `tools/halving-loop.sh`). The tree now
   carries **21 `.sh` files**, and shell has entered the live
   serving path (blocker 5 below). The class grew ~10× while
   registered as shrinking.
4. **Demo surface (`chat_server.py`) — UNCHANGED AND LIVE.**
   Still Python, still the front-end at `/srv/cordon-chat/`,
   serving the demo. It performs no inference (per ADR-004), but
   it has not been replaced or retired.
5. **NEW — Python governance & evaluation layer.** The Seal
   engine and issuance tool (`tools/seal/*.py`), the certification
   scorer (`tools/certification/certscore.py`), the
   certification-side diff (`tools/release/cert_diff.py`), the
   release measurement pack (`tools/release/measure_pack.py`) and
   Bleed's verdict machinery (`tools/bleed/bleed.py`,
   `run_eval.py`) are Python. These are not research toys: Seal's
   verdicts govern what may serve, the certification scorer's
   numbers are the programme's public proof, Bleed's marks are
   presented as verified truth. Governance and evaluation are
   doctrine-named functions (ADR-004, paragraph 1).
   **Sharpest instance:** the live preview's systemd unit now
   starts through the Seal guard — `cordon-one.service`
   `ExecStart=/srv/cordon-one/seal/seal_guard.sh 90163` — a shell
   wrapper around the Python Seal engine sits in front of the
   served model. A governance function in the serving path is
   implemented in shell + Python. Additionally, `seal_guard.sh`
   exists **only in the serving tree** — serving-path code that is
   not in the repository at all.
6. **NEW — Python training orchestration.** The ACE loop driver
   and contamination diff (`tools/ace/ace_loop.py`,
   `ace_diff.py`) and the atomic programme's driver
   (`tools/atomic/atomic_drive.py`) are Python. The burst/probe
   core is Cordon (`ace_model.cor`), but the steering — mix
   planning, lineage advance/quarantine decisions, contamination
   verdicts — is foreign. Training is a doctrine-named function.

## The gate itself — gaps found while auditing

`tools/compliance.cor` is Cordon-authored and honest, but its scan
has holes the programme should close in Phase 2:

- It flags `.py` but **not `.pyc`** — and the tree has two
  committed `.pyc` files (`tools/atomic/__pycache__/*.pyc`):
  compiled foreign artefacts the gate cannot see.
- It does not inventory the **live serving tree** (`/srv/...`),
  where the audit found serving-path shell/Python (incl. the
  repo-absent `seal_guard.sh`) that no repo scan can catch.
- The **subprocess surface**: 103 `system(` call sites in `.cor`
  sources (the compiler shells to `g++`, tools shell to `mv`,
  `find`, …). The gate inventories these as SUBPROCESS SURFACE
  without counting them as violations. Each is Cordon delegating
  to the host shell — a soft-purity surface Phase 2 addresses with
  governed native primitives.
- It excludes `./build/` by design (generated C++ lives there);
  correct for a source scan, but it means the gate's PASS line can
  never speak for blocker 2 — the register carries that, as now.

## Full inventory by class

### (a) Toolchain-critical — build / verify / govern / serve path

| Artefact | Function | Doctrine weight |
|---|---|---|
| `bootstrap/seed.cpp` | bootstrap transpiler (frozen) | blocker 1 |
| C++ codegen in `compiler/cordon.cor` | the compiler's only backend | blocker 2 |
| `tests/run_tests.sh` | conformance gate runner | C-005 (gates Cordon-authored) |
| `tools/seal/seal_engine.py` | governance enforcement — **live serving path** | governance |
| `tools/seal/seal_tool.py` | governance issuance (signing authority) | governance |
| `/srv/cordon-one/seal/seal_guard.sh` | live serving-path guard (shell; **not in repo**) | governance + C-005 |
| `tools/certification/certscore.py` | certification scoring | evaluation |
| `tools/release/cert_diff.py` | certification-side structure diff | evaluation/verification |
| `tools/release/measure_pack.py` | release measurement (scoreboard numbers) | evaluation |
| `tools/bleed/bleed.py` + `run_eval.py` | claim verification + its evidence harness | evaluation/verification |
| `tools/ace/ace_loop.py` | training orchestration, lineage decisions | training/governance |
| `tools/ace/ace_diff.py` | contamination gate on training data | governance |
| `tools/atomic/atomic_drive.py` | atomic programme training orchestration | training |
| `deploy/cordon_proxy.py` (+ live copies) | serving-path boundary (preview) | blocker 4 class |
| `deploy/pandora_relay.py` (+ live copies) | serving-path boundary (Pandora) | blocker 4 class |
| `/srv/cordon-chat/chat_server.py` | demo front-end (live) | blocker 4 |

### (b) Programme tooling — research instruments, migration candidates

Python (27): `tools/ace/{ace_gen,ace_profile,ace_teach}.py`
(stress generation, profiling, teacher pipeline);
`tools/atomic/{atomic_gen,phrasing_forge_pv,phrasing_pv,
phrasing_pv2,phrasing_train_pv}.py` (item generation);
`tools/bleed/gen_unfamiliar.py` (eval-set generation);
`tools/certification/certgen.py` — *flagged: generates the sealed
certification forms; a foreign generator of a sealed instrument is
trust-adjacent even though seals/diffs check its output*;
`tools/corpus-v2/{acquire,acquire2,acquire3,gensynth,overlap}.py`
(corpus acquisition/synthesis) — *flagged: C-004 names dataset
creation, conversion and validation tooling explicitly; these
migrate earlier than their class-(b) position suggests*;
`tools/oasis_{state,claims}.py` (Oasis motion + claim extraction);
`tools/pandora_compress/{build_pidx,burst,latstats,pack,
pack_report,probe_eval}.py` + `paged_server.py` — *flagged:
an experimental Python **server** in a retrieval path*;
`tools/pandora_{derived_probe,enhance}.py`;
`tools/pandora_public_proxy.py` — *flagged: live public serving
boundary for pandora.modula.digital (relay in front of the native
Pandora binary)*.

Shell (11): `tools/nova/{build,nova}.sh` — *flagged:
governance-adjacent (Nova generation is registry-gated)*;
`tools/seal/run_proofs{,2}.sh` — *flagged: proof harnesses for a
governance gate (C-005)*; `tools/preview-refresh.sh` — *flagged:
operates the serving path*; `tools/{eval-watcher,run-arms,
ratchet-loop,halving-loop}.sh` (experiment orchestration;
halving-loop is ADR-004 blocker 3's named file);
`experiments/exp100/{run_evals_par,run_sparse_evals}.sh`.

Compiled artefacts (2): `tools/atomic/__pycache__/*.pyc` —
foreign binaries committed to the tree; remove and gate against
(see gate gaps).

### (c) External harness — host glue, named as such

C-005 itself permits shell for bootstrap-class operations only
(build invocation, process start) — the items below are recorded
against that line: the closer an item sits to pure process-start,
the more defensible it is; anything carrying logic migrates.

`deploy/vps/{install_vps,backup_state,restore_state,healthcheck,
cordon-one-launch,smoke_test_local}.sh` — host provisioning,
backup, health and launch glue on the VPS host;
`deploy/vps/{verify_checkpoints,verify_rc2_integrated}.sh` —
*flagged: verification-flavoured host glue; their verdicts feed
release confidence, so they migrate with class (a)'s runner work,
not with the host glue*; `bootstrap/build.sh` — *flagged: builds
the seed; toolchain-adjacent, retires with blocker 1*; the four
`.service` systemd units (host service layer).

### What is pure — for the record

The core holds: the compiler, tensor runtimes, LM, training,
distillation, governance *core*, lifecycle, dataset tool and
learner are `.cor` (248 files); the Pandora serving binary is
native (`/srv/pandora-db/bin/pandora_db`); every model artefact is
Cordon-native in origin (C-004: zero foreign model artefacts);
the compliance gate itself is Cordon-authored. The impurity is
real but it is a *shell around a pure core* — tonight's tracks
built fast in Python at the edges, and two of those edges (Seal,
certification) are load-bearing.

## Migration sequence (summary — full plan in LANGUAGE-PROGRAMME.md)

Ordered by doctrinal weight; every step preserves the
stage2==stage3 fixpoint and re-runs the compliance gate:

1. Seal engine + tool → Cordon (governance, live serving path).
2. Certification scorer + cert_diff → Cordon (evaluation integrity).
3. Bleed → Cordon (verification verdicts).
4. ACE loop/diff + atomic driver → Cordon (training orchestration).
5. Release measurement pack → Cordon.
6. Serving boundary (proxies, chat server) → Cordon-served,
   using the language's existing `net_*` primitives.
7. Shell orchestration → the Cordon-authored runner (blocker 3),
   including the gate harnesses and `seal_guard.sh`'s disappearance
   into the Seal engine itself.
8. Class (b) instruments in measured order (generators that feed
   gates first; Oasis/Compress research instruments last).
9. seed.cpp → audit-only; C++ backend → direct native emission
   (blockers 1–2; the v2.1 Accelerate work — deepest, started as
   feasibility in parallel, landed last).

*Audit method: `git ls-files` census at the branch tip, the
compliance gate's own source read line by line, ADR-004
cross-reference, and direct inspection of the live serving trees
and systemd units. Counts are reproducible from the commands in
the programme worklog.*
