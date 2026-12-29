# Cordon × DIMON — the anchoring linkage

*Status: designed and written 2026-12-29; **prototype EXECUTED the same day**
after Andrei's plain go-ahead (main chat, 13:24 GMT) cleared the execution-risk
stop on the fresh clones (see §7 for the full execution record). In-repo homes:
this file → `docs/DIMON-ANCHOR.md`, the research digest →
`docs/research/crypto-mechanisms-digest.md`, the tool → `tools/dimon_anchor.cor`,
the driver → `tools/dimon-anchor.sh`, the evidence → `docs/dimon-anchor-evidence/`
(all on the dedicated branch `cordon-dimon-anchor` off `cordon-one/first-useful`,
never main).*

## 1. Why this exists

Cordon's trust machinery is strong on integrity and weak on exactly one thing:
**nothing outside Cordon's own files vouches for any of it.** Checkpoint
manifests, `.prov` lineage chains and governance records are all recomputable
by anyone holding the bytes — but the governance chain is sealed with
HMAC-SHA256, so only a holder of the shared keyfile can verify a promotion
record, and that same key holder could regenerate the entire history
undetected. `tools/govern.cor` already names the mitigation — its `anchor`
subcommand prints the chain head "so it can be recorded outside the system" —
but until now there was no *outside system* to record it in. DIMON, Modula's
own chain, is that outside system: an independent, Ed25519-signed,
CometBFT-consensus ledger whose state is committed by a sparse Merkle tree
with offline-verifiable inclusion proofs. The linkage is: **Cordon produces
hashes; DIMON witnesses them.**

## 2. Research digest (summary; full text with citations in the research doc)

Researched 2026-12-29 from standards and technical sources (RFC 6962,
RFC 3161, RFC 8032, EIP-20, IPFS docs, Crosby & Wallach, OpenTimestamps,
ethereum.org, Lamport et al. via secondary sources):

- **Hash chains** give tamper-evidence for edit/delete/reorder — *only*
  against a verifier holding an independently kept head. The chain's owner
  can regenerate a self-consistent history, and tail truncation is invisible
  from inside the chain.
- **Merkle trees** compress a set commitment into one root and give
  O(log N) inclusion (and append-only consistency) proofs — worthless if the
  root itself isn't obtained from a trusted channel.
- **Signatures vs MACs** is the crux: HMAC proves "someone with the shared
  key", to key holders only, with no non-repudiation. An asymmetric signature
  (Ed25519) is verifiable by anyone holding only the public key.
- **Content addressing** makes any copy self-verifying, but guarantees
  neither availability, authorship, nor time.
- **Anchoring** (committing a digest into a hard-to-rewrite history) proves
  *existence no later than T* plus *integrity since T* — never authorship,
  truth, or quality.
- **Consensus** solves agreement among mutually distrusting writers. A
  single-operator system (Cordon) does not need its own consensus — it needs
  a witness it doesn't control alone, which is what borrowing DIMON's
  multi-validator consensus provides.
- **Tokens** solve scarce transferable units among distrusting holders —
  a problem provenance does not have. **Smart contracts** solve neutral
  automatic enforcement among distrusting parties — also not this problem.

## 3. Mechanism map for Cordon

| Mechanism | State in Cordon | Evidence |
|---|---|---|
| Hash-linked append-only ledger | **HAVE** — govern registry chain (`prev=`/`mac=`), `.prov` lineage chain, V1 cursor parent chain | `tools/govern.cor`, `compiler/cordon.cor` (prov writers), `one/v1/checkpoint.cor` |
| Merkle trees / inclusion proofs | **MISSING in Cordon** (zero hits in the codebase; the only trees are Huffman coding trees). **HAVE on the DIMON side** — sparse Merkle over state + `dimon-proof-verify` | `chain/dimon/merkle.go`, `chain/cmd/dimon-proof-verify` |
| Digital signatures (public verifiability) | **MISSING** — no asymmetric crypto anywhere in the toolchain; "signed governance" means HMAC-SHA256. Ed25519 is the repeatedly recorded future step | `docs/CONSTITUTION.md` §105–111, `tools/govern.cor` header |
| MACs (HMAC-SHA256) | **HAVE** — govern v2/v3 records, core Ledger, Governor/revocation MACs, V1 session state | `tools/govern.cor`, `core/ledger.cor` |
| Content addressing | **HAVE** — CPAK chunk digests validated before admission, checkpoint manifest hash = sha256(SHA256SUMS.txt), whole-artifact SHA-256 identities | `core/chunks.cor`, `one/v1/checkpoint.cor` |
| External anchoring / timestamping | **MISSING** — `govern anchor` only prints the head for manual external recording; nothing consumes it | this document is the fix |
| Consensus | **NOT APPLICABLE to Cordon itself** (single authoritative writer); consumed from DIMON, whose CometBFT validator set is genuinely multi-writer | §2 |
| Token mechanics | **NOT APPLICABLE** — provenance records aren't spent, transferred or scarce. tDIM appears only as the devnet fee that pays for anchor transactions | §2 |
| Smart-contract rule execution | **NOT APPLICABLE** — DIMON has a closed tx-type registry, no general contracts; Cordon's governance rules already execute deterministically off-chain and their *outcomes* are what gets anchored | §2 |

The real gaps, in order: (1) no external witness for any Cordon hash;
(2) no public verifiability (HMAC-only). This linkage closes (1) and borrows
DIMON's Ed25519/consensus layer to blunt (2): an anchored govern head or
checkpoint hash is thereafter attested by DIMON validator signatures, not by
Cordon's key alone. Fully closing (2) — Ed25519 signing inside Cordon —
remains the recorded future step and is out of scope here.

## 4. The linkage as designed

**What anchors, and when (cadence: per event, batched by nature — never
per-token or per-request):**

| Artifact | Digest anchored | Cadence |
|---|---|---|
| V1 verified checkpoint | manifest hash = `sha256(SHA256SUMS.txt)`, only after the cold-verification `verified` receipt exists | once per verified checkpoint (every 8,192 steps) |
| Governance chain head | `sha256(registry file)` at the moment of anchoring, with the head MAC recorded in the anchor bundle | on every PROMOTE/ROLLBACK, or at minimum daily while the registry is active |
| Pandora DB changelog head | `sha256(changelog file)` at the moment of anchoring | per changelog append batch / daily |

**Vehicle.** DIMON has no anchor/note/memo transaction type and no
arbitrary-data field — by design ("no personal data on chain, ever"). It
does have a purpose-built digest-registration surface: `asset_create` (and
`token_create`) carry a validated `metadata_sha256` that is stored
immutably on the on-chain Asset record with creator and creation height.
The linkage uses `asset_create` with `--cap 1`, edition label
`cordon-anchor:<label>`, fee 10,000 dim (burned), from a dedicated devnet
anchor account. Semantic caveat, stated plainly: the on-chain record is an
asset registration whose metadata digest *is* the Cordon artifact hash —
the interpretation lives in the anchor bundle and this document, not in the
tx type. A purist `anchor` tx type (lookup-by-digest) is the recorded
follow-up; the DIMON survey itemised its exact blast radius
(`tx.go`, `state.go`, `validate.go`, `kvstore.go`, `merkle.go`,
`app.go`, `client.go`, `indexer.go` + tests) for when Andrei wants it.

**Components.**
- `tools/dimon_anchor.cor` (Cordon) — recomputes and verifies artifact
  hashes, refuses to prepare an anchor for a checkpoint that fails its
  manifest/`verified` check, emits the digest + canonical anchor record,
  and re-verifies an artifact against an anchored digest.
- `tools/dimon-anchor.sh` (shell glue — ADR-004's recorded orchestration
  blocker, named not hidden) — sequences: tool prepare → `dimond tx
  asset-create` → `dimond query asset` → `dimond query proof` →
  `dimon-proof-verify` → writes the anchor bundle (receipt, asset record,
  Merkle proof, proof-verification output, artifact re-verification).
- A **fresh 4-validator devnet** built from dimon main `15d4bdc6`
  (chain-id `dimon-devnet-anchor-1`), with its own genesis-funded anchor
  account — *not* the long-lived Dimon View heartbeat devnet, whose binary
  (`f91649b0`) is old and whose single funded account is the viewer
  operator's. Devnet keys live server-side (0600) in the established
  locations; no real value exists or moves (genesis allocation only, fees
  burned).

**Verification (the whole point).** Given a checkpoint directory and its
anchor bundle, an independent verifier:
1. recomputes the manifest hash (`dimon_anchor verify`, or `sha256sum`
   by hand) — must equal the anchored digest;
2. reads the Asset record back from any DIMON node (`dimond query asset`)
   — `metadata_sha256` must equal the digest, at the recorded height;
3. checks the tx receipt (height, Dimon tx_id, CometBFT tx hash) against
   `/block?height=H` and `/tx?hash=…`;
4. verifies the sparse-Merkle inclusion proof of the Asset record against
   the AppHash in the block H+1 header with `dimon-proof-verify`;
5. concludes: *these exact checkpoint bytes existed, in exactly this form,
   no later than that block's time, and the record of them is committed by
   the DIMON validator set* — without trusting Cordon's files, Cordon's
   HMAC key, or the person presenting the checkpoint.

**First worked example (EXECUTED 2026-12-29):** checkpoint `s90112`,
manifest hash
`6d3f04862a679e294311f3572a2d16f213d43342c172c2b136fc1a52ea480fa8`
(= sha256 of its `SHA256SUMS.txt`; `sha256sum --strict -c` passes on all
four files and the `verified` receipt names this digest). Anchored **twice**
on `dimon-devnet-anchor-1` — the first run's driver stopped after the
broadcast because block H+1 did not exist yet when it read the AppHash
(driver fixed with a wait loop; the anchor itself had already landed), the
second run went through the patched driver end-to-end:

| | Asset 1 | Asset 2 |
|---|---|---|
| Height | 18 | 65 |
| Dimon tx_id | `52a0c8c5bbd62be0af1b0337cb60ce68d62b3f05a350952184f17f2cbeaddc93` | `46f6330b378e82042a1eee5c65a17a0cf93ca647a8be4cd68bf2b2715ac9f2a1` |
| CometBFT tx hash | `1724E01616A3FAA1361867D4B4E58EBBF8A1B6D09FEB9506182FA2921B346BCB` | `D0A1D985809608BA956D4F2FC7BA2DE091CB07D4F24C2CD654D3CE8C8C68A89E` |
| AppHash (block H+1) | `00aebd013c14d98e36d2083593416bd3b0753111510b74015f5b7e6a04399c14` | `dff2fe92d7b29eb66e4f081e95d5bed779aac61e2b4a12298ffbe94d81d75fc3` |
| Proof verify | `verified: true`, value_sha256 `9bbafab9…` | `verified: true`, value_sha256 `b2e4ba98…` |

Both were then re-verified **independently**: digest recomputed from the
checkpoint bytes with `sha256sum` alone, asset records and fresh proofs
read from a *different* validator (node2) than the anchoring used (node0),
AppHash taken from that node's block H+1 header, proofs checked offline
with `dimon-proof-verify` — both `verified: true`. Fee per anchor:
exactly 10,000 dim, burned (anchor account 1,000,000,000 → 999,980,000 dim
after two anchors). Full receipts, proofs and verify outputs:
`docs/dimon-anchor-evidence/`.

## 5. What this proves — and what it does not

**Proves:** existence-before-a-time and byte-integrity of the anchored
artifact; that Cordon's self-referential chains (govern head, checkpoint
lineage) had exactly those heads at anchor time, so later wholesale
regeneration of Cordon-side history becomes detectable; public
verifiability of the *witness* (anyone can check the DIMON side).

**Does not prove:** that a checkpoint is *good* (scores, honesty of
training, correctness of data — a bad checkpoint anchors as happily as a
good one); that the artifact was created at anchor time (only no later);
authorship beyond the anchor account's key; anything about real-world
value. Anchoring is a notary, not a judge. It also does not make DIMON
production-ready: this is devnet-only, unaudited, no issuance/custody/
validators work is touched or implied.

## 6. Safety posture

Devnet/test keys only; no mainnet, no issuance, no custody, no validator
changes on any production path; the parked DIMON worktrees and frozen
builder clone untouched; the live V1 trainer and its checkpoints read-only
(hashing only); no merges to any main; Stress Point V2 untouched.

## 7. Execution record (2026-12-29)

The fresh DIMON clone (`/root/dimon-linkage`, at main `15d4bdc6`) triggered
a runtime execution-risk check on the clone command's output, and work
stopped there. Andrei's plain go-ahead (main chat, 13:24 GMT 2026-12-29) —
*"build and run code from the /root/dimon-linkage clone and a fresh cordon
clone, start the anchor devnet, run the s90112 anchor end-to-end, and
commit the tool + docs to a dedicated branch"* — cleared exactly that
scope, and the run proceeded:

- **DIMON build + tests:** `dimond` and `dimon-proof-verify` built from
  `15d4bdc6` with go1.25.9. `go test ./...` in `chain/`: **exit 0, all 10
  packages ok** (app, dimon, dimond, dimon-proof-verify, dimon-tools,
  dimon-token-studio, dimon-observe, indexer, observability, tokenstudio),
  zero failures — measured in this run; the previously circulating
  "suite 10/10" claim is superseded by this recorded run.
- **Cordon toolchain:** fresh clone, `bootstrap/build.sh` →
  **FIXPOINT OK** (stage2 == stage3), cordon 1.10.0. One fix was needed:
  `dimon_anchor.cor` as drafted lacked the `fn main()` wrapper every
  Cordon program needs (the govern.cor pattern); added.
- **Tool checks:** `manifest` recomputed s90112's digest to the expected
  value; `verify` MATCHed the real digest and refused (exit 1) a wrong
  one; `prepare` refuses unverified checkpoints by construction.
- **Devnet:** fresh 4-validator chain `dimon-devnet-anchor-1` built from
  `15d4bdc6`, workdir `/root/anchor-devnet` on the VPS, RPC/P2P on
  127.0.0.1:26660–26667, anchor account genesis-funded 1,000,000,000 dim
  (valueless test units; key file 0600, server-side only). **Left
  running** as the witness for future checkpoint anchors; footprint
  measured at ~40 MB RSS per node (~160 MB total). Restart:
  `/root/anchor-devnet-up.sh` on the VPS (idempotent — reuses the
  existing chain data and key).
- **Anchors:** s90112 anchored as assets 1 and 2 (see §4), each
  independently re-verified from a second validator. Runtime details the
  design flagged as to-confirm are now confirmed: the broadcast receipt
  is a flat document with top-level `asset_id`, `height`, `tx_id`,
  `cometbft_tx_hash`; the AppHash source is the block H+1 header, and
  the driver must *wait* for block H+1 (first run's only failure).
- **Govern / Pandora heads:** designed, not anchored in this pass — no
  govern registry exists yet on the V1 line (no promotion has ever been
  recorded, so there is no chain head to witness), and the Pandora
  changelog head waits on the Pandora service. The tool's `hashfile`
  path for both is built and exercised (it reproduces the s90112
  manifest digest from `SHA256SUMS.txt`).

**Follow-ups, recorded:** a dedicated DIMON `anchor` tx type
(lookup-by-digest) instead of the `asset_create` vehicle; Ed25519 signing
inside Cordon to close the public-verifiability gap natively; anchoring
wired into the checkpoint cadence so each new verified checkpoint anchors
automatically; govern-head anchoring on the first PROMOTE/ROLLBACK.
