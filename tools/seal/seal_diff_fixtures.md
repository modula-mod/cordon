# Seal port — differential fixtures and results

Language Programme Phase A, step 1: `tools/seal/seal_tool.py` and
`tools/seal/seal_engine.py` ported to `seal_tool.cor` /
`seal_engine.cor` over the shared layer `seal_common.cor` (with
`runtime/json.cor`, `runtime/base64.cor`, `runtime/ed25519.cor`,
`runtime/sha512.cor`). The Python originals were removed in the
same commit, after the differential below passed in full.

## Method

A scratch harness (Python, run from `/tmp` on the build host —
never in-tree) built fixture artefacts and ran both
implementations against identical inputs:

- Fixture artefacts: `art1` (payload files + a correct
  two-space-format `SHA256SUMS.txt` + `verified` marker), `art2`
  (no sums file — sorted order), `art3` (quarantined in the
  fixture registry). The fixture registry used the real format
  (`registry_format`, list `entries` with `manifest_sha256`).
- Issuance used the real issuer key for the SERVE/RESTRICTED
  paths (fixture artefacts in scratch only; the real registry
  was never touched and the fixture seals were never deployed),
  plus two throwaway PEM keys for the loader and untrusted-key
  paths.
- Engine comparisons are byte-for-byte on stdout plus exit
  code, run on identical seal files. Issuance stdout is
  compared modulo the `seal_id:` and `written:` lines
  (`issued_at` is wall-clock); issued bodies must be equal
  modulo `issued_at`, and every issued signature must verify
  under the reference implementation.

## Cases (32/32 PASS)

Issuance (6): canonical issue (exit/stdout, body, signature);
experimental issue (same three); fixture-key issuance through
the Cordon tool (PEM loader; key_id matches the Python tool's);
untrusted-key issuance (Python tool, for the engine case below).

Engine (21), each on both engines with identical output:
SERVE canonical (Python-issued seal), SERVE canonical
(Cordon-issued seal), RESTRICTED experimental (both issuers),
NO_SEAL, SEAL_TAMPERED (body field edited), ARTEFACT_TAMPERED
(payload edited), ARTEFACT_UNVERIFIABLE (sums file edited),
SIGNATURE_INVALID (signature byte flipped), SIGNATURE_MISSING
(unsigned envelope), SIGNATURE_INVALID (algorithm field),
SIGNATURE_UNTRUSTED_KEY, KEY_REVOKED, SEAL_REVOKED,
QUARANTINED, LINEAGE_NOT_CANONICAL, UNKNOWN_SEAL_CLASS
(hand-signed body with an unrecognised class), SEAL_UNREADABLE
and REGISTRY_UNREADABLE (verdict + reason + exit only — the
Python's detail suffix embeds its runtime's exception text,
which no port can reproduce verbatim; this bound is also
stated in `seal_common.cor`).

Tool refusals (5), stderr compared exactly: canonical refused
for an experimental manifest (exit 3), quarantined refused
(exit 3), exposed key mode 0644 refused (exit 1), missing key
file (exit 1), missing artefact directory (exit 1).

## Result

SEAL DIFFERENTIAL: 32/32 PASS. Compliance at this step:
36 → 34 violations. The deployed serving path still runs its
own deployed copies; switching it is a separate governed act —
this step changes the repo only.
