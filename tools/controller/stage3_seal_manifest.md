# Stage 3 SEAL MANIFEST — sealed instruments, frozen 2026-12-31

Registration: docs/v1/MISSION-INTELLIGENCE-FIRST-REGISTRATION.md
(commit 052b5a4455892b71aa576176d52308594a1a0d78, written before
any Stage 3 training material was generated).

Generator: tools/controller/stage3_gen.cor
  sha256 3d3b507d9686c9583a8207904673e6ff27153b25b48ec2b357000c2a45ef7c45
  mode: sealed (bank S / sealed pairings / abstention set)

Sealed sets (never trained on, never tuned against):
- S3-SEL.tsv   240 items (20 x 12 ops, bank S phrasings,
  operand LCG seed 314159)
  sha256 803b8011eaeab65baea15d4a0bd50a245e95f02b0687484ad37c75162b6d036c
  labels: 240/240 execution-verified, 0 mismatches (controller
  labels subcommand, 2026-12-31).
- S3-COMP.tsv  60 items (10 pairings x 6, LCG seed 271828)
  sha256 866f0b0b2d31a4c9f948806b0dc952823e1bad62368b9941e369b0e279c64e3b
  expected answers computed by the two-step executor rule at
  generation; generation aborted on any executor failure (none).
- S3-ABS.tsv   120 items (40 unsupported / 40 ambiguous /
  40 missing-information; all labels OOV by derivation)
  sha256 4bb60995a38a454ee538737fe06f39e98e709354b0a87ceb73bec1f941ce23bd
  labels: 120 OOV, 0 mismatches.

The generator file also carries the code path that produced
these sets and nothing else at seal time; the Stage 3 TRAINING
generator mode is added in a later commit, after this seal.
Any change to a sealed file invalidates every measurement taken
against it; the hashes above are the reference.
