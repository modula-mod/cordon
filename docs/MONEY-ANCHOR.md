# modula Money × Cordon × DIMON — the Money anchor tool

*Status: built and tested 2026-12-29 on branch `cordon-money-linkage-1229`
(PR-ready only; nothing merged). The transport leg (actually submitting
to a DIMON chain via `tools/dimon-anchor.sh`) has **not** been run for
Money records — it is gated on the same go-ahead as the sibling track's
pipeline. This tool stops at prepare/verify.*

## 1. What this is

`tools/money_anchor.cor` is the Cordon side of the Money anchoring
linkage designed in the linkage design document (modula Money × Cordon
× DIMON, 2026-12-29). It extends the sibling track's machinery —
`tools/dimon_anchor.cor`, `tools/dimon-anchor.sh`, and the
`cordon-anchor-bundle v1` format described in `docs/DIMON-ANCHOR.md` —
to modula Money records. It is not a parallel system: same bundle
format, same anchor vehicle, same verification discipline.

The three roles, briefly:

- **Money (Stripe Connect) is the payment rail.** Provider state is the
  money truth; Greenfield keeps its append-only mirror. This tool moves
  no money and changes none of that.
- **DIMON devnet is the tamper-evident ledger of record for Money
  events.** Each final Money event is committed to by SHA-256 and the
  digest is anchored on the devnet via `asset_create`'s
  `metadata_sha256` field. Only the 32-byte digest and the
  `cordon-anchor:money-…` edition label go on-chain — **no amounts, no
  account ids, no provider references on-chain**.
- **Cordon governs and proves.** The canonical record format, the
  hash-chain over Money anchor records, and this verification tool are
  Cordon-side.

## 2. The canonical Money Anchor Record v1

One record per final Money event (final states only — e.g.
`creator.tip-settled`, `creator.tip-refunded`, `creator.gift-settled`,
`creator.payout-completed`, and the governance pseudo-event
`money.scheme-activated`). Canonical serialisation: UTF-8 JSON, keys in
exactly this order, no whitespace, integers as bare numbers:

```json
{"v":1,"scheme":"modula-money-anchor/v1","eventType":"creator.tip-settled","aggregateType":"creatorTip","aggregateId":"<tip_id>","provider":"stripe","providerReference":"<pi_…>","amountMinor":500,"currency":"GBP","senderCommit":"<sha256 hex of sender account_id>","creatorCommit":"<sha256 hex of creator account_id>","occurredAt":"<RFC3339 UTC, seconds>","prevHash":"<hex of previous record's eventHash, or GENESIS>"}
```

- `eventHash = SHA-256(canonical bytes)`.
- Account ids appear only as SHA-256 commitments, and only inside the
  Greenfield-held record — never on-chain.
- `prevHash` chains Money anchor records into one tamper-evident
  sequence per deployment (the govern pattern): rewriting any earlier
  record breaks every later record's chain, and the DIMON-anchored
  digests make the break externally detectable.

The server writes the canonical bytes; this tool hashes the stored
bytes exactly as they are and refuses anything off-scheme.

## 3. The tool

```
money_anchor prepare <record.json> <label>
money_anchor verify  <record.json> <bundle> [prev-record.json]
money_anchor hashfile <path>
```

- `prepare` — requires `"v":1` and `"scheme":"modula-money-anchor/v1"`
  present in the record's exact bytes; prints two lines:

  ```
  anchor_digest <sha256 hex of the file's exact bytes>
  anchor_record cordon-anchor-v1 kind=money label=<label> event_sha256=<hex>
  ```

  Refuses (exit 1, reason on stderr) on a missing file or a scheme
  mismatch. Usage errors exit 2, mirroring `dimon_anchor.cor`.

- `verify` — recomputes the digest and checks the anchor bundle:
  1. the bundle header's `record` line must contain
     `event_sha256=<digest>`;
  2. the bundle's `.asset.json` must carry the digest as its
     `metadata_sha256` value;
  3. `.proof-verify.txt` must be non-empty and show the proof
     verifier's pass (see §5);
  4. if `prev-record.json` is given, this record's `prevHash` field
     must equal the SHA-256 of the previous file's exact bytes.

  Prints `MATCH event_sha256 <hex>` and exits 0 only on MATCH;
  otherwise prints `MISMATCH <reason>` and exits 1.

  `<bundle>` is the bundle path the driver wrote: the header file is
  at `<bundle>` itself, with siblings at `<bundle>.receipt.json`,
  `<bundle>.asset.json`, `<bundle>.proof.json` and
  `<bundle>.proof-verify.txt` (the `dimon-anchor.sh` layout). A
  directory containing a `bundle` header file is also accepted.

- `hashfile` — prints `sha256 <hex>` of a file's bytes; the same
  helper as the sibling tool, for chaining.

## 4. The bundle format

Unchanged from the sibling track (`cordon-anchor-bundle v1`): the
header file written by `dimon-anchor.sh` —

```
cordon-anchor-bundle v1
record cordon-anchor-v1 kind=money label=<label> event_sha256=<hex>
chain_id <chain id>
height <height>
asset_id <asset id>
app_hash <app hash>
```

— plus the sibling files `<bundle>.receipt.json` (the `asset-create`
broadcast receipt), `<bundle>.asset.json` (the Asset record read back
from state; its `metadata_sha256` is the anchored digest),
`<bundle>.proof.json` (the sparse-Merkle inclusion proof) and
`<bundle>.proof-verify.txt` (the output of `dimon-proof-verify`
against the AppHash at height+1).

## 5. Proof-verify success marker — recorded assumption

Per DIMON's `docs/PROOF-VERIFY.md`, `dimon-proof-verify` exits
non-zero with nothing on stdout for every refusal, and on success
prints exactly one JSON object naming what was verified, including the
AppHash in canonical lower-case hex. The tool therefore accepts a
non-empty `.proof-verify.txt` containing `"app_hash"` as the pass
marker. **Assumption:** the exact JSON field spelling (`app_hash`)
comes from that document's output description; the sibling track's
pipeline has not yet produced a real bundle, so this marker must be
re-confirmed against the first real `.proof-verify.txt` before the
verify path is treated as chain-proven.

## 6. What a MATCH proves — and what it does not

A `MATCH` proves: this exact Money event record (type, aggregate,
provider reference, amount, currency, party commitments, timestamp)
existed in exactly this byte form no later than the DIMON block height
in the bundle, and the Greenfield hash-chain from genesis to this
record is internally consistent.

It does **not** prove: that the underlying payment was legitimate,
that Stripe's record is correct, that the amount was right, or who
authorised anything. Anchoring is existence + integrity evidence, not
truth, not authorship, not a payment guarantee. HMAC govern records
(where used) prove key-holder authorisation only; Ed25519 public
verifiability remains Cordon's recorded future step.

## 7. Worked command sequence

```
# 1. The server writes the canonical record bytes (Greenfield side).
#    record.json holds exactly the canonical serialisation of §2.

# 2. Cordon side: validate the scheme and emit the digest + anchor record.
money_anchor prepare record.json money-tip-123
#   anchor_digest <hex>
#   anchor_record cordon-anchor-v1 kind=money label=money-tip-123 event_sha256=<hex>

# 3. Transport (NOT run by this tool; gated on the sibling track's
#    go-ahead): dimon-anchor.sh submits the digest via dimond
#    asset-create, reads the Asset back, fetches the inclusion proof,
#    runs dimon-proof-verify, and writes the bundle files of §4.

# 4. Anyone, later, with only the record + bundle (+ previous record):
money_anchor verify record.json bundle [prev-record.json]
#   MATCH event_sha256 <hex>      (exit 0)
```

## 8. Tests

`tests/money_anchor_test.sh` builds the tool with the repo toolchain
and exercises it against fixture records and a hand-built fixture
bundle: a MATCH case, a tampered-record MISMATCH, a wrong-previous
MISMATCH, and a missing-scheme refusal. The fixture bundle is a
**format fixture only** — its `asset.json` / `proof-verify.txt` are
fabricated in the sibling format; it is not a real chain proof, and no
chain submission was made.
