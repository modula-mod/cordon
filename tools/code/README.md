# Cordon Code — pipeline tooling

**Status: EXPERIMENTAL programme tooling, 2026-12-30.** Built under
the Cordon Code charter (`docs/v1/CORDON-CODE.md`) for the domain's
first practical-specialist milestone: read a real codebase of ours,
propose a patch, compile it, and produce an independent evidence
pack. **Nothing here merges, lands or deploys anything. Human
approval is the final release authority (charter §5).**

## The pipeline

| Stage | Tool | What it does |
|---|---|---|
| READ | `reader.sh` | Allowlisted reader. Refuses credential/key classes, Seal trust material, preview-private stores and Nodus-private content *by construction*, before any open; no network command exists in it. Emits path + sha256 + content. |
| SPEC | `specs/` | The independent specification a patch is judged against, written from governing documents before the patch exists. |
| PROPOSE | `propose.sh` | Verifies a generator-authored unified diff applies cleanly to a pristine copy of its target; produces the candidate + provenance hashes. The original is never touched. |
| VERIFY | `verify.sh` | The tiered loop of charter §2 — V (compiler), C1 (spec tests), C2 (property checks), C3 (held-out transfer) — each reported separately, then mutation qualification of the suites (§3) and a contamination check against the sealed certification forms. Test translation units are assembled by `extract.cor`, which slices the candidate's own functions mechanically (byte-identical), so tests exercise the candidate's code, never a hand copy. Independent expectations come from the spec and the system `date` oracle. |
| PACK | `pack.sh` + `packs/` | Assembles the evidence pack in the charter's 8-item format (§5), including the mandatory *what this pack does NOT prove*. |

## Milestone runs

- `packs/2026-12-30-webgate-wallclock/` — milestone 1: the webgate
  wall-clock honesty patch (the 2026-12-30 completeness audit's
  1970-timestamp finding), proposed against the Cordon repo itself.

## Generation, honestly labelled

In milestone 1 the patch's generator is *tool-assisted*: an
assistant author plus this procedural tooling. The served neural
model was not consulted — its API requires authorization this
pipeline does not hold — and the charter's measured baseline (§4:
15/15 trained shapes, 8/16 unseen, constant-slips) is the standing
evidence for what unaided neural generation currently does. The
pipeline's verify side is the product at this rung; generation
provenance is recorded in every pack.
