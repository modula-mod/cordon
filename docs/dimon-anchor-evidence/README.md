# Cordon × DIMON anchor evidence — first execution, 2026-12-29

Everything in this directory was produced by the first end-to-end run of
the linkage described in `docs/DIMON-ANCHOR.md` (Andrei's go-ahead, main
chat 13:24 GMT 2026-12-29). All figures below were measured in that run.

## Builds

- DIMON from `/root/dimon-linkage` at main `15d4bdc6`, go1.25.9:
  `dimond` + `dimon-proof-verify` built clean. `go test ./...` in
  `chain/`: **exit 0 — 10/10 packages ok, zero failures** (app, dimon,
  dimond, dimon-proof-verify, dimon-tools, dimon-token-studio,
  dimon-observe, indexer, observability, tokenstudio). See
  `build-and-test.txt`.
- Cordon from a fresh clone: `bootstrap/build.sh` → **FIXPOINT OK**
  (stage2 == stage3 generated identical C++), cordon 1.10.0.
  `tools/dimon_anchor.cor` built to `build/dimon_anchor` (one fix vs the
  draft: added the `fn main()` wrapper, the govern.cor pattern).

## Devnet

Fresh 4-validator chain, chain-id `dimon-devnet-anchor-1`, built from
`15d4bdc6` — *not* the long-lived Dimon View heartbeat devnet. Workdir
`/root/anchor-devnet` (VPS), RPC/P2P 127.0.0.1:26660–26667, anchor account
`dmn1afr6fpk5jtxcwmebwcpzpchg64kwug3thpzzb4cxea3oyipey3ijyfx3djla`
genesis-funded 1,000,000,000 dim (valueless test units; key 0600,
server-side only, never printed or committed). Left running as the
witness chain; measured footprint ~40 MB RSS per node (~160 MB total),
height 90 a few minutes after the anchors. Restart script:
`/root/anchor-devnet-up.sh` (idempotent).

## The artifact

V1 checkpoint `s90112` (`/workspace/cordon-one-v1/checkpoints/v1/s90112`).
Manifest digest recomputed three ways in this run — `sha256sum --strict -c`
(all four files OK), the anchor tool's `manifest`, and the tool's
`hashfile` on `SHA256SUMS.txt` — all agree, and the checkpoint's
`verified` receipt names the same digest:

`6d3f04862a679e294311f3572a2d16f213d43342c172c2b136fc1a52ea480fa8`

## The anchors (digest on-chain, twice)

| | Asset 1 | Asset 2 |
|---|---|---|
| Height | 18 | 65 |
| Dimon tx_id | `52a0c8c5bbd62be0af1b0337cb60ce68d62b3f05a350952184f17f2cbeaddc93` | `46f6330b378e82042a1eee5c65a17a0cf93ca647a8be4cd68bf2b2715ac9f2a1` |
| CometBFT tx hash | `1724E01616A3FAA1361867D4B4E58EBBF8A1B6D09FEB9506182FA2921B346BCB` | `D0A1D985809608BA956D4F2FC7BA2DE091CB07D4F24C2CD654D3CE8C8C68A89E` |
| AppHash (block H+1) | `00aebd013c14d98e36d2083593416bd3b0753111510b74015f5b7e6a04399c14` | `dff2fe92d7b29eb66e4f081e95d5bed779aac61e2b4a12298ffbe94d81d75fc3` |
| Proof value_sha256 | `9bbafab98b069832aea5322c7e5d2028ced5314ca7b99e7c7665dfcab44b5528` | `b2e4ba98f583630f2055ef967a9e300833ff7253e9d570e05f0222ddb3db56ea` |
| Fee | 10,000 dim burned | 10,000 dim burned |

Asset 2 is the patched driver's clean start-to-finish run (the first
driver run stopped after the broadcast: block H+1 did not exist yet when
it read the AppHash — the driver now waits for it). Asset 1's bundle was
completed with the identical commands by hand. Both assets carry
`metadata_sha256` = the s90112 manifest digest, edition
`cordon-anchor:s90112`, creator = the anchor account, `created_height`
as tabled. Anchor account after both: 999,980,000 dim, sequence 2.

## Independent verification

A separate pass trusting nothing from the anchoring step: digest
recomputed from the checkpoint bytes with `sha256sum` alone; asset
records and **fresh proofs read from node2** (the anchoring used node0);
AppHash from node2's block H+1 header; `dimon-proof-verify` offline.
**Both proofs: `verified: true`** (`independent-verify/proof1-verify.txt`,
`proof2-verify.txt`). The tool's own `verify` also MATCHed the digest
and refused a wrong digest with exit 1 during tool checks.

## Files

- `s90112-asset1.*` / `s90112-asset2.*` — broadcast receipt, on-chain
  asset record, Merkle proof document, proof-verify output,
  artifact-verify output; `s90112-asset2.bundle` is the driver's bundle
  summary.
- `independent-verify/` — node2 asset reads + proof-verify outputs.
- `build-and-test.txt` — the build/test lines quoted above.
