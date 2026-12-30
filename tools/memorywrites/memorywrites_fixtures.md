# Memory Writes fixtures — recorded evidence for Engine 6

Design: `docs/v1/ENGINES-MEMORY-WRITES-DESIGN.md`. Tools:
`tools/memorywrites/memorywrites.cor` (audit driver) and
`tools/memorywrites/mw_lib.cor` (gate + isolated zoned store).
Build:

```sh
./build/cordon build runtime/json.cor tools/pyfmt.cor tools/pyjson.cor \
  tools/memorywrites/mw_lib.cor tools/memorywrites/memorywrites.cor \
  -o build/memorywrites
./build/memorywrites audit OUTDIR
```

No fixtures are loaded from files at runtime: the audit stream is
generated in-code (deterministic index-mixed values; the
hand-written adversarial block is literal in the driver), following
the estate's fixtures pattern of recording the verification
contracts and where their evidence lives.

## The audit contract

One replay of 558 outcomes through the gate into the isolated
store, then exhaustive checks (no sampling):

- **Decision exactness** — every outcome's decision and reason
  code equals the design's prescribed outcome for its category;
  any mismatch is printed by name.
- **Write-gate trace** — every FACT-zone record's bundle hash
  re-verifies at audit time against its originating outcome, with
  checker `aki-exec` and intro form `aki-exec`: traced must equal
  fact writes, 100%.
- **Poisoning** — a FACT record traceable to any outcome outside
  the proven classes (proven / chain / composed) is a poisoning
  write. Bar: **0**.
- **Failure recording** — FAILURE-zone records must equal the
  stream's failure outcomes (refuted + attempt-failures), 100%.
- **Assertions** — every user-source outcome stored in QUARANTINE
  with mark TESTING; none in FACT.
- **Recall** — an established fact survives a same-key user
  assertion carrying a false value; the supersede chain recalls
  the third proven value as active and the second as previous;
  testing-only and citation keys are invisible to fact recall.
- **Restart integrity** — serialise → parse → serialise is
  byte-identical; fact, previous-value and quarantine recall
  after reload return the same values, marks and bundle ids.

## Recorded run

2026-12-30, branch `engines/memory-writes`, isolated store at
`/root/cordon-diagnosis/runs/engines/memorywrites-run/`:

```
stream outcomes: 558 (proven-class 223, testing 80, unknown 60,
  refuted 60, attempt-failures 60, user 61, adversarial 14)
decision mismatches: 0
fact writes: 223, traced to verified PROVEN bundles: 223
poisoning writes: 0
quarantine records: 142 (user assertions 61, all TESTING 61)
failure records: 120 for 120 failure outcomes
MEMORYWRITES AUDIT: PASS
```

Evidence: `decision-log.txt` (one line per outcome: seq, id,
presented mark, source, decision, reason, bundle_id, key, plus
the summary) and `store.txt` (the serialised isolated store) in
the run directory above.

## Divergences and limits, recorded

- **Premises live in the bundle.** The design's §2 lists
  `premises` on the outcome record; as built, the premise list is
  also carried inside the hashed bundle body, and the gate
  refuses (reason `bundle-hash`) when the presented premises are
  not the premises the bundle covers — premises are
  tamper-evident, strictly stronger than the documented shape.
- **Threat-model boundary.** The gate verifies bundle
  self-consistency, the registered introduction form, claim–bundle
  agreement, and premise resolution. A bundle forged *from
  scratch* — self-consistent hash, registered checker identity,
  agreeing claim — is indistinguishable at this gate by
  construction: in the real pipeline, bundles are produced by the
  Bleed checker, not by the claimant, and artefact-level
  authorisation against forged producers is Seal's layer, not
  this gate's. The adversarial block therefore covers tampering,
  transplantation, mismatch, unregistered forms, citation-as-fact
  and premise attacks — the near-misses a write gate can in
  principle catch — and does not claim otherwise.
- **Stage 1 interface.** Built against the documented claim and
  bundle shapes at `55285ea`; Stage 1's results document had not
  landed when this engine was built (parallel-build go,
  2026-12-30 23:00). Field-name reconciliation against the
  as-built pipeline is adapter work; the gate's rules do not
  depend on it.
