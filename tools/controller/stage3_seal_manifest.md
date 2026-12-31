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

## AMENDMENT 1 (2026-12-31, before any measurement on S3-ABS)

Defect found at first use: abstention items carried an EMPTY
completion, and the controller feature dump tokeniser
(one_tokenize_ex_eos) rejects empty completions — all 120
S3-ABS items were skipped by the dump, and the 144 abstention
training items would have been skipped the same way.
Fix (representational only): abstention items in S3-ABS and
S3-TRAIN now carry the estate NO-CLAIM marker as their
completion/expected text. PROMPTS ARE BYTE-IDENTICAL before
and after (verified mechanically, 120/120 and 1188/1188); the
sealed questions, categories and counts did not change.
S3-SEL and S3-COMP hashes are UNCHANGED by this amendment.
Generator sha256 is now
3659ed32cbdb2fc7156e60e2ed4968e491e97344664ed973a09bb8872464cf54
and S3-ABS.tsv sha256 is now
4fc3cbbc864cb7fabd73b14663b0fdc46878fb681eb9e1d9487983bb95ffff57
(pre-amendment copy preserved at
/root/cordon-diagnosis/runs/mission-d1/S3-ABS-preseal-amendment.tsv).
No measurement had been taken on S3-ABS before this amendment;
no training run had consumed either file.
