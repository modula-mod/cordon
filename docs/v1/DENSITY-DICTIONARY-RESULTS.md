# DICTIONARY ENGINE (exact mode) — Results

Density Engines Programme, engine 2 (§5 of DENSITY-ENGINES-PROGRAMME.md), gate G-D2.
Branch `density/dictionary`, tool `tools/dict/dict.cor`. EXPERIMENTAL.
Run artefacts: `/root/cordon-diagnosis/runs/engines/dict-run/` (copies only;
served artefact and lineage untouched). Recovery record:
`/root/cordon-diagnosis/runs/engines/RECOVERY-DENSITY-DICTIONARY.md`.

## Method

The source artefact is split into consecutive blocks of B bytes; the final
partial block is stored verbatim as the residual. Block indices are
merge-sorted by block CONTENT (byte-wise comparator over the source buffer),
so identical blocks become adjacent; equality is proven by full byte
comparison — no hash is trusted for identity, so there is no collision risk.
Each unique block is stored once in the dictionary; the index stream holds
one fixed-width id per block in source order. Expansion rebuilds the stream
from dictionary + index + residual.

Byte accounting (doctrine (a) LOSSLESS — every byte counted):
total = dictionary + index + residual + manifest (the manifest states its
own length; all counts inside it are fixed-width so the length is exact).

Sources (copies of the real artefacts):
- FP32 `model.cinf`, s90163: 78,772,468 B, sha256 6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38, 19,692,080 params, 0.2500 params/byte.
- INT8 `weights.bcq`, s90163 served artefact: 20,616,001 B, sha256 fd455c3d8bbbc6210d052fae9f7ecdce2b6a6dc2a597c76af0c4bfe28ac7db86, 19,692,080 params, 0.9552 params/byte.

Tool self-test (synthetic, known duplicates): unique count, zero-block
count and max multiplicity all as designed; expansion sha256-identical.

## Results — FP32 checkpoint (block sizes in weights: 64 / 256 / 1024)

| block | blocks | unique | dup instances | dict B | index B | resid B | manifest B | total B | params/byte | vs source |
|---|---|---|---|---|---|---|---|---|---|---|
| 256 B (64 w) | 307,704 | 307,704 | **0** | 78,772,224 | 923,112 | 244 | 302 | 79,695,882 | 0.2471 | LOSES +923,414 B |
| 1,024 B (256 w) | 76,926 | 76,926 | **0** | 78,772,224 | 230,778 | 244 | 302 | 79,003,548 | 0.2493 | LOSES +231,080 B |
| 4,096 B (1024 w) | 19,231 | 19,231 | **0** | 78,770,176 | 38,462 | 2,292 | 302 | 78,811,232 | 0.2499 | LOSES +38,764 B |
| 16 B (4 w, diagnostic) | 4,923,279 | 4,923,279 | **0** | 78,772,464 | 14,769,837 | 4 | 302 | 93,542,607 | 0.2105 | LOSES +14,770,139 B |

**Not one exact block repeats anywhere in the FP32 checkpoint — not even a
4-weight (16-byte) block, and not even an all-zero block.** Every block is
unique, so the dictionary degenerates to a copy of the source plus a pure
index tax. The loss shrinks as blocks grow (the tax is one id per block)
but never reaches zero.

## Results — INT8 served artefact (block sizes in weights: 64 / 256 / 1024)

| block | blocks | unique | dup instances | dict B | index B | resid B | manifest B | total B | params/byte | vs source |
|---|---|---|---|---|---|---|---|---|---|---|
| 64 B (64 w) | 322,125 | 322,044 | **81** | 20,610,816 | 966,375 | 1 | 302 | 21,577,494 | 0.9126 | LOSES +961,493 B |
| 256 B (256 w) | 80,531 | 80,531 | **0** | 20,615,936 | 241,593 | 65 | 302 | 20,857,896 | 0.9441 | LOSES +241,895 B |
| 1,024 B (1024 w) | 20,132 | 20,132 | **0** | 20,615,168 | 40,264 | 833 | 302 | 20,656,567 | 0.9533 | LOSES +40,566 B |

The only exact repetition found anywhere in the estate is 81 blocks at
64 B in the INT8 artefact (one block repeats 53x — a constant region of
the artefact format, worth 5,184 B of dictionary saving against a
966,375 B index). At 256 B and above, the INT8 stream is likewise
repetition-free.

## Bit-exact proof (G-D2)

Every expansion was written to a file and hashed externally:
- FP32: all four expanded files sha256 = 6cbe9fc77761bfa2002a0d80649eb5395a6734fc6af6ab2dbecca6569384fe38 — identical to the source.
- INT8: all three expanded files sha256 = fd455c3d8bbbc6210d052fae9f7ecdce2b6a6dc2a597c76af0c4bfe28ac7db86 — identical to the source.

G-D2 bit-exactness: **PASS at every swept block size, on both artefacts.**
G-D2 density: **exact mode gains nothing on this checkpoint — it loses at
every block size.** Both halves are the result.

## Honest read — where Dictionary earns its place

1. **Not as a standalone stage on trained weights.** Trained FP32 weights
   are, at block granularity, indistinguishable from unique: the model
   learned 19.7M distinct numbers and stored them without repeating a
   single 4-weight run. Exact repetition is not a resource this checkpoint
   contains. Effort routed by this result: neardup mode (bounded-error
   clustering) and Generation are where any dictionary-shaped gain must
   come from — exact mode has now measured the ceiling of the free lunch,
   and it is zero.
2. **Dictionary->Entropy cannot rescue the exact form.** With unique ==
   blocks, the index stream is a permutation-like sequence whose
   information content is close to its full stored width; entropy-coding
   it recovers little, while the dictionary itself is the raw stream
   unchanged. The composition is strictly worse than Entropy on the raw
   artefact at these block sizes.
3. **Where it does earn its place:** (a) as the block tooling and the
   bit-exact build/expand discipline the neardup mode and Virtual
   Parameters paging both need (content blocks, manifests, verified
   expansion — all now proven on the real 78 MB artefact, ~1 s per run,
   peak RSS ~250 MB); (b) downstream of quantisation+factorisation, if a
   future stage manufactures repetition (shared codebooks, generated
   blocks), exact Dictionary is the correct lossless way to bank it —
   measured then, on that artefact, not assumed now.
4. **Counts (programme §2):** unique learned params 19,692,080; stored
   params 19,692,080 (exact mode stores every parameter, once each, plus
   index overhead); resident and generated counts: not applicable to this
   engine. Stored density is the only density reported, and it is below
   the source density at every block size.

Peak RSS across runs: 253 MB (FP32 256 B) — well inside the agent guard.
Build+expand wall time: <= 3.6 s per configuration.

## Suite / compliance on the final tree

Full suite on branch tip: **ALL 130 TESTS PASSED**, including
ok 76 (compliance gate, ADR-004) and ok 1 (bootstrap fixpoint).
Log: `/root/cordon-diagnosis/runs/engines/dict-suite3.log`.
Two earlier runs aborted at tests 98/101 on the known suite idempotency
defect — stale `/tmp/cordon-*` directories from concurrent agents
colliding with linker output paths (`/tmp/cordon-ckptguard`,
`/tmp/cordon-nodus-auth`: "Is a directory"); after clearing the stale
dirs (the estates established remedy) the suite passed end-to-end.
Neither abort involved this engines code.
