# Purity audit — every non-Cordon artefact in the tree, classified

Programme: Cordon Language Programme, Phase 1 (purity audit).
Mandate (Andrei, 2026-12-29 23:49): "ensure it's 100% pure Cordon."
Audit date: 2026-12-30. Tree audited: branch `cordon-one/first-useful`
at `369d5d0`, clean clone, 833 files (248 `.cor`).
Method: full file census of the tree; the compliance gate's own rules
(`tools/compliance.cor`, ADR-004) re-applied file by file; per-file
provenance from `git log --diff-filter=A` (the commit that first added
the file). Nothing in this audit repairs anything; it classifies and
recommends. Repairs belong to the migration plan
(`docs/v1/LANGUAGE-PROGRAMME.md`) and to governed decisions.

## 1. Where the tree stands against its own gate

The gate (`tools/compliance.cor`) fails the tree today, and the
failure has grown since the retro-check recorded in
`docs/v1/MAIN-MERGE-CHECKS.md`:

- **40 violations, all `PYTHON FILE (C-001)`** — the 39 recorded at
  main tip `4631a02`, plus one added since:
  `tools/seal/evidence/v2_negative_suite.py` (Seal v2, `fbabd36`,
  2026-12-30). No foreign-source violations (the only `.cpp` is the
  inventoried seed) and no foreign model artefacts (no
  `.gguf/.onnx/.pt/.pth/.safetensors` anywhere in the tree).
- **26 BLOCKER lines** — the four inventoried ADR-004 migration
  blockers: the bootstrap seed (1 file), the C++ code-generation
  backend (1 standing line), shell orchestration (24 `.sh` files),
  and the demo surface. Blockers are visible by design and do not
  fail the gate; violations do.

Andrei's decision (2026-12-30 00:22) stands over everything below:
**no waiver** on the compliance gate; remediation is this
programme's job; **silent inventory extension is forbidden** — no
file leaves the violation list by being quietly written into an
inventory. Each file leaves by being ported, removed, or formally
inventoried through a governed decision recorded as such.

## 2. Classification scheme

Every non-Cordon artefact is classified as exactly one of:

- **(a) Toolchain-critical** — the build, test, release or serving
  chain cannot run without it, or it *is* a gate/enforcement
  component the doctrine requires to be Cordon-authored (C-005).
- **(b) Programme tooling** — instruments and drivers built by the
  programme's own tracks (training, evaluation, research). Not on
  the toolchain's critical path, but squarely inside the functions
  C-001 names (language, intelligence, training, evaluation,
  optimisation, governance, inference).
- **(c) External harness** — host-platform material around Cordon:
  deployment configuration, CI definitions, one-shot acquisition
  scripts, evidence harnesses, specification inputs. It performs no
  Cordon function itself.

Recommended fates use the gate's own three exits only: **port**
(rewrite in Cordon, behaviour preserved or honestly superseded),
**remove** (delete; the need is past or belongs elsewhere), or
**inventory** (formally inventory by governed decision — the only
fate that requires Andrei's recorded approval, and the only one
this audit recommends sparingly).

## 3. The 40 Python violations, per file

### 3.1 Toolchain-critical (a) — port first

These sit on the serving or release path, or are themselves gates.
The doctrine's sharpest edge lands here: C-005 requires gates and
enforcement to be Cordon-authored, and today two of the programme's
proudest boundaries are enforced by Python.

| File | Provenance | Why (a) | Fate |
|---|---|---|---|
| `tools/seal/seal_engine.py` | `70d8a6f`, 2026-12-29, Seal foundation | The Seal engine is the serving path's authorisation gate: the preview starts only on its SERVE verdict. A release gate written in Python. | **Port — step 1 of the migration.** The boundary's credibility argues for it: artefact authorisation should be Cordon verifying Cordon. |
| `tools/seal/seal_tool.py` | `70d8a6f`, 2026-12-29, Seal foundation | The issuance half of the same gate (canonical seal issuance, registry-gated). | **Port**, with the engine. |
| `tools/certification/certscore.py` | `5960678`, 2026-12-29, Rung 1+2 instruments | The certification scorer. A Python scorer certifying a Cordon model is precisely the shape C-001/C-005 forbid; no Rung 1 result should rest on it. | **Port**, before any certification run is treated as official. |
| `tools/certification/certgen.py` | `5960678`, 2026-12-29, Rung 1+2 instruments | Generates the sealed certification forms the scorer consumes; generator and scorer are one instrument. | **Port**, with the scorer (seals re-issued under the Cordon generator; the anti-fishing rule applies — a failed form is never regenerated to hunt a pass). |
| `tools/release/cert_diff.py` | `2ece55a`, 2026-12-29, release pipeline | The release-side contamination diff — a release-gate check (structure + shape against the sealed sets). | **Port**, with the other gates. |
| `tools/corpus-v2/overlap.py` | `51d89be`, 2026-12-29, corpus v2 | The contamination overlap check for corpus v2 — a gate function over training data, twin of `cert_diff`. | **Port**, with the other gates. |

### 3.2 Programme tooling (b) — port in doctrinal order

Training and evaluation functions first (C-001 names them), then
research tooling. Priorities are the migration plan's business;
the classification and fate are the audit's.

| File | Provenance | Role | Fate |
|---|---|---|---|
| `tools/ace/ace_diff.py` | `e14a886`, 2026-12-29, ACE | Contamination diff (structure + shape) for curriculum material. | Port (gate-adjacent; moves with §3.1's gates in practice). |
| `tools/ace/ace_gen.py` | `e14a886`, ACE | Verified stress-item generator. | Port. |
| `tools/ace/ace_loop.py` | `e14a886`, ACE | Burst loop driver (training function). | Port. |
| `tools/ace/ace_profile.py` | `e14a886`, ACE | Per-family/per-level profiler (evaluation). | Port. |
| `tools/ace/ace_teach.py` | `e14a886`, ACE | Teacher-trace admission pipeline (training). | Port. |
| `tools/atomic/atomic_drive.py` | `d9bdef4`, 2026-12-29, atomic programme | Burst driver for the operations curriculum (training). | Port. |
| `tools/atomic/atomic_gen.py` | `d9bdef4`, atomic programme | Micro-gate / curriculum item generator. | Port. |
| `tools/atomic/phrasing_forge_pv.py` | `297647d`, 2026-12-29, completeness directive | Phrasing Forge generator (960 items sealed into training). | Port — and the sealed sets it generated must be re-derivable from the port before they are relied on further. |
| `tools/atomic/phrasing_pv.py` | `b750687`, 2026-12-29, pv-l1 stage record | Held-out phrasing probe generator (sealed). | Port, same re-derivation condition. |
| `tools/atomic/phrasing_pv2.py` | `297647d`, completeness directive | Second held-out phrasing probe generator (sealed). | Port, same re-derivation condition. |
| `tools/atomic/phrasing_train_pv.py` | `5f6cc8d`, 2026-12-29, cumulative mastery | Phrasing-diversity training supplement generator. | Port. |
| `tools/bleed/bleed.py` | `2aca71b`, 2026-12-29, Bleed v0 | The Bleed checker prototype — destined for the serving path, where it cannot arrive as Python. | Port. |
| `tools/bleed/gen_unfamiliar.py` | `4631a02`, 2026-12-29, Bleed v1 | Unfamiliar-claims evaluation set generator. | Port with Bleed (or retire into the port's test fixtures, by the port's own record). |
| `tools/bleed/run_eval.py` | `2aca71b`, Bleed v0 | Bleed evaluation harness. | Port with Bleed. |
| `tools/release/measure_pack.py` | `2ece55a`, 2026-12-29, release pipeline | Release measurement pack (paired battery, RSS, scoreboard row). Evaluation function. | Port. |
| `tools/pandora_derived_probe.py` | `bdb2c53`, 2026-12-29, Pandora Workstream C | Probe for the derived semantic layer. | Port. |
| `tools/pandora_enhance.py` | `bdb2c53`, Pandora Workstream C | The gated enhancement pipeline that admitted 218 derived artefacts into Pandora's layer. | Port. |
| `tools/oasis_claims.py` | `8919d9e`, 2026-12-29, Oasis v1 | SAV claim extraction for reconciliation — the seed of the preserved entity-level claim-graph direction. | Port, as part of that direction. |
| `tools/oasis_state.py` | `cac75c4`, 2026-12-29, Oasis v0 | The Oasis state store / motion-cycle engine. Off the serving path by Andrei's ruling; the living layer itself. | Port, as part of the claim-graph direction. |
| `tools/pandora_compress/build_pidx.py` | `4ba8dc3`, 2026-12-29, Pandora Compress | PCAPX index builder. | Port if Pandora Compress continues; the pack toolchain stands or falls with the workstream's own verdict. |
| `tools/pandora_compress/burst.py` | `4ba8dc3`, Pandora Compress | Compression burst driver. | Port, same condition. |
| `tools/pandora_compress/latstats.py` | `4ba8dc3`, Pandora Compress | Latency statistics for the paged-serving experiment. | Port, same condition. |
| `tools/pandora_compress/pack.py` | `4ba8dc3`, Pandora Compress | PCAPX pack writer. | Port, same condition. |
| `tools/pandora_compress/pack_report.py` | `4ba8dc3`, Pandora Compress | Pack measurement report. | Port, same condition. |
| `tools/pandora_compress/probe_eval.py` | `4ba8dc3`, Pandora Compress | Probe evaluation for packed serving. | Port, same condition. |
| `tools/corpus-v2/gensynth.py` | `51d89be`, 2026-12-29, corpus v2 | Synthetic shard generator for corpus v2 (one-shot; the corpus is built and manifested). | **Remove.** Synthetic generation, when needed again, belongs to the Cordon dataset tool (which ADR-004 already counts as conforming). |

### 3.3 External harness (c)

| File | Provenance | Role | Fate |
|---|---|---|---|
| `deploy/cordon_proxy.py` | `e351213`, 2026-12-29, Refinement 01 | The live preview's public proxy / demo surface (ADR-004 blocker 4 family). Performs no intelligence function — inference is the Cordon binary's — but it is user-facing serving surface. | **Port** (replace with the Cordon-served front end; `one/v1/http.cor` + `one/v1/server.cor` already exist). Highest priority within (c). |
| `deploy/pandora_relay.py` | `5a933a5`, 2026-12-29, Pandora preview fix | Read-only relay into the Pandora worker namespace for the preview. | **Port** (Pandora serving is Cordon: `pandora/*.cor`, `one/v1/pandora.cor`). |
| `tools/pandora_public_proxy.py` | `8d81ac1`, 2026-12-29, Pandora Workstream D | The hardened public proxy at pandora.modula.digital. | **Port**, with the relay. |
| `tools/seal/evidence/v2_negative_suite.py` | `fbabd36`, 2026-12-30, Seal v2 | The negative-test harness whose 13 denials are the Seal boundary's regression evidence. A test harness, not the gate itself. | **Port with the Seal engine** — its cases must survive as Cordon tests, or the boundary loses its regression net when the engine ports. |
| `tools/pandora_compress/paged_server.py` | `4ba8dc3`, 2026-12-29, Pandora Compress | The paged-serving experiment's server. The experiment was measured and **not admitted** (p95 latency fails); it serves nothing. | **Remove.** A Python server must never be the seed of a serving path. |
| `tools/corpus-v2/acquire.py` | `51d89be`, 2026-12-29, corpus v2 | One-shot external corpus acquisition. | **Remove** (corpus built and manifested; acquisition is not a standing function). |
| `tools/corpus-v2/acquire2.py` | `51d89be`, corpus v2 | One-shot acquisition, second shard set. | **Remove.** |
| `tools/corpus-v2/acquire3.py` | `51d89be`, corpus v2 | One-shot acquisition, third shard set. | **Remove.** |

**Tally for the 40:** port 35, remove 5, inventory 0. The audit
recommends inventory for *none* of the Python files: every one of
them implements a function Cordon exists to perform, and
inventorying any of them would be the silent-extension failure in a
formal costume.

## 4. The inventoried blockers (ADR-004) — already governed

These are not violations. They are recorded here so the audit's
census is complete, with their ADR-004 migration paths; this
programme does not re-decide them.

- **Blocker 1 — `bootstrap/seed.cpp`** (class (a); provenance
  `12e9d8e`, 2026-12-26, the ADR-003 self-hosting rewrite). The
  frozen C++ bootstrap transpiler. Fate per ADR-004: shrink to
  audit-only as direct native code generation lands (v2.1
  Accelerate); retire from the trusted path when a Cordon-authored
  bootstrap chain exists. Until then strict compliance must not be
  claimed — and is not.
- **Blocker 2 — the C++ code-generation backend** (class (a)).
  `compiler/cordon.cor` emits C++ intermediates (under `build/`,
  generated, excluded from the source scan) and invokes a C++20
  toolchain. Fate per ADR-004: direct native code emission (C-11).
- **Blocker 3 — shell orchestration** (class (c); 24 files). The
  gate prints every `.sh` as a BLOCKER line, so the class is
  inventoried as a class — but note the drift: ADR-004's text
  (2026-12-26) names two files (`tests/run_tests.sh`,
  `tools/halving-loop.sh`); the class has since grown to 24,
  including files now on the serving path. Per-file provenance:
  `bootstrap/build.sh` `12e9d8e` 2026-12-26; `tests/run_tests.sh`
  `12e9d8e` 2026-12-26; `tools/halving-loop.sh` `bb5cd5c`
  2026-12-26; `tools/run-arms.sh` `e1cd73a` 2026-12-26;
  `tools/ratchet-loop.sh` `809e537` 2026-12-27;
  `experiments/exp100/run_evals_par.sh`, `run_sparse_evals.sh`
  `e7eeb0a` 2026-12-27; `deploy/vps/*.sh` (8 files) `517b42d` /
  `10ea7ac` 2026-12-28; `tools/eval-watcher.sh`,
  `tools/preview-refresh.sh` `e351213` 2026-12-29;
  `tools/nova/build.sh`, `tools/nova/nova.sh` `3ab49e9` 2026-12-29;
  `tools/seal/run_proofs.sh` `70d8a6f`, `run_proofs2.sh` `aae6e4a`,
  `serve_guard.sh` `a81de76` 2026-12-29; `tools/seal/
  release_snapshot.sh`, `tools/seal/evidence/v2_swap_test.sh`
  `fbabd36` 2026-12-30. Fate per ADR-004: a Cordon-authored runner
  (conformance suite v2.0; halving loop v1.9). Within the class,
  the migration plan sequences the serving-path shell
  (`serve_guard.sh`, `release_snapshot.sh`) first — the Seal
  boundary's moving parts should be Cordon-authored for the same
  reason as its engine. A governed clarification is recommended
  (not taken here): record in ADR-004 that the blocker-3 inventory
  is class-level, as the gate already treats it.
- **Blocker 4 — the demo surface.** ADR-004 named `chat_server.py`;
  that file no longer exists in the tree. The surface's current
  form is §3.3's proxies (`deploy/cordon_proxy.py`,
  `tools/pandora_public_proxy.py`) plus the static public pages
  (§5). The Python members are violations, not blockers — they
  postdate the doctrine. Fate as in §3.3: port.

## 5. Everything else non-Cordon in the tree

For completeness of the census. None of the following is an
implementation of a Cordon function, and none is flagged by the
gate; each class is recorded with its standing.

- **Host deployment configuration** (class (c)): systemd units
  `deploy/cordon-eval-watcher.service`,
  `deploy/vps/cordon-one.service`, `deploy/vps/pandora-db.service`,
  `deploy/vps/pandora-public.service`; web-server configuration
  `deploy/vps/nginx-pandora.modula.digital.conf`,
  `deploy/vps/nginx-cordon-one.conf.example`,
  `deploy/vps/Caddyfile.example`. These configure the host OS
  around Cordon; they cannot be Cordon-authored in any meaningful
  sense. **Recommended fate: formally inventory by governed
  decision** as external harness — the audit's only inventory
  recommendation, and it is a recommendation, not an act.
- **CI definition** (class (c)): `.github/workflows/cordon.yml` —
  the hosting platform's CI dialect. **Recommended fate: formally
  inventory by governed decision**, same act as above; if CI ever
  moves on-box to the Cordon runner, it converts to remove.
- **Static web content**: `web/pandora/index.html`,
  `web/pandora/api.html` — the public Pandora pages (blocker 4
  family as surface, but static content, not implementation).
  Fate: they retire or are served by the Cordon front end when
  §3.3's proxies port; no separate act needed.
- **Evidence captures**: `docs/v1/evidence/evidence-surface-*.html`
  (3 files) — recorded renderings from the Evidence Surface work.
  Data, not implementation. Retain as evidence.
- **Specification inputs**: `docs/spec/*.pdf` (4 files), including
  the Native Evolution & Essence Architecture PDF that ADR-004
  takes as its source of truth. Documents that govern Cordon, not
  code that performs it. Retain.
- **Documentation**: 107 `.md` files (`docs/`, `docs/v1/`,
  `docs/adr/`, readmes). The doctrine governs implementations,
  not prose. Retain.
- **Data and evidence artefacts** (Cordon-native formats and
  records; not implementations): `datasets/` (33 files — corpora,
  manifests, prepared/eval splits), `dataset/` (4), `runs/`
  (145 files — run logs, curves, `.cds` compiled datasets,
  `docs/v1/retired.sha256`), `experiments/` (106 files — the
  compressed model artefacts `.cpak`, `.c100`, `.c1000`, `.c500k`,
  `.cfnd`, `.cfront` and their logs), `derived/` (3 — manifests
  and admission ledgers), `docs/multimodal-samples/` (9 `.png`
  test fixtures), and the `.txt/.log/.json/.jsonl/.tsv` records
  throughout. The model artefacts are Cordon-native in origin —
  produced by the toolchain from Cordon definitions — which is
  what C-004 requires. Retain.
- **Gate-generated scratch**: `compliance-list.txt` at the repo
  root is written by `tools/compliance.cor` itself on every run.
  Not an artefact of authorship. **Recommended fate: remove**
  (and let the gate write it under `build/`).

## 6. Findings the census surfaced

1. **A gate blind spot: `.pyc`.** `tools/atomic/__pycache__/
   atomic_drive.cpython-312.pyc` and `atomic_gen.cpython-312.pyc`
   are checked into the tree. The gate flags `.py` by suffix;
   compiled Python bytecode walks past it. The files are derived
   artefacts of two §3.2 violations and disappear with them, but
   the blind spot is the gate's, not the files'. **Recommendation
   (governed, not taken here):** extend `tools/compliance.cor` to
   flag `.pyc`/`__pycache__`, and remove the two files now.
2. **Out-of-tree Python exists and is named.** The Cordon Code
   verified-generation harness prototype lives outside the tree at
   `/root/cordon-code-sample/` (`gen_sample.py`, `fix_run.py`),
   recorded as prototype tooling in `docs/v1/CORDON-CODE.md` §7–8.
   It is not a violation — the gate governs the tree — but the
   audit records the standing rule the charter already implies:
   **it must not enter the tree as-is.** When the harness is
   productised, it enters as Cordon or not at all.
3. **The violation count is still growing.** The 40th file landed
   on 2026-12-30 (Seal v2's evidence harness), after the no-waiver
   decision. Every track that reaches for Python "temporarily"
   re-opens the gate failure the programme exists to close. The
   migration plan therefore includes a standing rule for new work,
   not only remediation of the old.
4. **No foreign model artefacts, no foreign source beyond the
   seed.** The C-004 side of the doctrine is clean: every model
   artefact in the tree is a Cordon-native format, and the single
   `.cpp` is the inventoried seed. The purity problem is exactly
   one language deep — Python tooling — which is what makes it
   tractable.

## 7. Summary

| Class | Count | Port | Remove | Inventory (governed) |
|---|---|---|---|---|
| Python (a) toolchain-critical | 6 | 6 | 0 | 0 |
| Python (b) programme tooling | 26 | 25 | 1 | 0 |
| Python (c) external harness | 8 | 4 | 4 | 0 |
| **Python total** | **40** | **35** | **5** | **0** |
| Shell (blocker 3, inventoried) | 24 | per ADR-004 | — | already inventoried |
| Bootstrap seed (blocker 1) | 1 | per ADR-004 | — | already inventoried |
| Host config + CI | 8 | 0 | 0 | 8 (recommended) |
| `.pyc` derived bytecode | 2 | 0 | 2 | 0 |

The gate goes green when the 40 Python files have left by port or
removal and no new foreign implementation has taken their place.
The order, the fixpoint discipline and the domain-primitives
phase that follows are the migration plan's subject:
`docs/v1/LANGUAGE-PROGRAMME.md`.
