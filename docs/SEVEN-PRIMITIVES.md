# Cordon Seven Native Runtime Primitives

All seven runtime primitives are implemented in **100% pure `.cor`** on isolated branch `runtime/seven-primitives` (branched from `inf/cordon-inf-engine` `9c82b05`) with zero new handwritten C++, zero Python, and zero external libraries.

## Modules Delivered

| # | Primitive | Source File | Core Capability |
|---:|---|---|---|
| 1 | **Cordon Time Machine** | `runtime/time_machine.cor` | Fork live `InfStreamState` + `InfEpisodicMem` into `N` isolated branches; explore independently; AKI-verify; commit only the best verified branch or abort bit-exact. |
| 2 | **Intelligence Compiler** | `runtime/intel_compiler.cor` | Track repeated AKI-verified solution classes; at threshold `k`, emit a reusable sandboxed pure-`.cor` skill, enforce static safety allowlist + 64-bit FNV-1a signature, and execute directly. |
| 3 | **Living Neural Architecture** | `runtime/living_arch.cor` | Adaptive per-skill rank & Pandora byte-budget controller under a strict fixed total byte budget (`delta_bytes == 0`); reallocates capacity from saturated donors to struggling recipients using proportional need (`failure_rate / rank`). |
| 4 | **Knowledge Dependency Graph** | `runtime/knowledge_graph.cor` | Nodus provenance + `depends_on` DAG; authoritative base updates cascade `STALE` invalidation and exact topological recomputation; peer disagreements at comparable confidence propagate `CONFLICT`. |
| 5 | **Counterexample Engine** | `runtime/counterexample.cor` | Generates metamorphic test suites (original, entity rename, clause reorder, wording paraphrase, contradiction injection); audits invariance and emits structured targeted CEL corrective lessons on any break. |
| 6 | **Intelligence Transactions** | `runtime/intel_tx.cor` | ACID learning transaction manager (`tx_begin` / `tx_apply_delta` / `tx_evaluate_and_finalize`); auto-rolls back bit-exact (`max_diff == 0.0`) on AKI failure or forgetting regression; commits signed hash-chained lineage with point-in-time recovery. |
| 7 | **Intelligence Capsules** | `runtime/capsules.cor` | Portable binary `.ccap` format (metadata, provenance, permission bitmask, specialist weights, skills, Nodus facts, embedded tests, 64-bit FNV-1a signature) with fail-closed Governor + AKI admission gate onto a target Moliboo without replacing its core. |

## Verification & Proof Suite

### Typecheck & Native Build
```bash
OMP_NUM_THREADS=2 /workspace/cordon-inf/build/cordon check \
  inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor \
  runtime/time_machine.cor runtime/intel_compiler.cor runtime/living_arch.cor \
  runtime/knowledge_graph.cor runtime/counterexample.cor runtime/intel_tx.cor \
  runtime/capsules.cor tests/seven_primitives_proofs.cor
```
Result:
```text
OK ...: 194 declaration(s), 155 fn, 0 AI declaration(s) - all checks passed
```

### Executed Native Proof Results (`tests/seven_primitives_proofs.cor`)
```text
=== CORDON SEVEN NATIVE RUNTIME PRIMITIVES PROOF SUITE ===
PASS [1/7] Time Machine: abort_max_diff=0.0 ep_exact=true | committed_branch=1 pos=8->12 bogus_leak=false
PASS [2/7] Intelligence Compiler: promoted_at_k=2 exec(25C)=770 exec(100C)=2120 | tamper_rejected=true unsafe_rejected=true
PASS [3/7] Living Neural Arch: delta_bytes=0 ranks=[4,4,4,4]->[2,2,6,6] | static_MSE=2.10351112929704 adaptive_MSE=2.012406363461009
PASS [4/7] Knowledge Graph: cascade_recompute=(6->12, 18->36) | peer_conflict_propagated=(base_b, derived_c, derived_d=CONFLICT)
PASS [5/7] Counterexample Engine: invariant=5/5 (contradictions_caught=1) | brittle=1/5 (breaks=4, cel_lessons_emitted=4)
PASS [6/7] Intelligence Tx: bad_tx=ROLLBACK(max_diff=0.0) | good_tx=COMMIT(gen=1, lineage=VALID) | recover_gen0_diff=0.0
PASS [7/7] Intelligence Capsules: valid=MOUNTED(core_intact=true) | tampered=REJECTED overpriv=REJECTED bad_test=REJECTED
=== ALL 7/7 NATIVE PRIMITIVE PROOFS PASSED ===
```

## Reproducible Command
```bash
OMP_NUM_THREADS=2 /workspace/cordon-inf/build/cordon build \
  inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor \
  runtime/time_machine.cor runtime/intel_compiler.cor runtime/living_arch.cor \
  runtime/knowledge_graph.cor runtime/counterexample.cor runtime/intel_tx.cor \
  runtime/capsules.cor tests/seven_primitives_proofs.cor \
  -o /tmp/seven_primitives_proofs && /tmp/seven_primitives_proofs
```
