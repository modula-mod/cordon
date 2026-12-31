# Density Engine 5 (extension study) — ORDER-1 ENTROPY: measured, and stopped

Branch `density/entropy-o1` (sibling of `density/entropy`, base `b0086cf`)
Claim type **(a) LOSSLESS only** — this study makes no capability claim.
Run artefacts: `/root/cordon-diagnosis/runs/engines/density-next/`
Recovery: `/root/cordon-diagnosis/runs/engines/RECOVERY-DENSITY-NEXT.md`

## Question

ENT1 (order-0 static range coding) lands within 0.06–0.13% of the
chunked order-0 floor on every artefact it has coded. The only
stored-weight headroom the Entropy results left open was higher-order
structure. This study measures it before building anything: the order-1
conditional entropy H1 = H(X_n | X_{n-1}) of the quantised streams,
against their order-0 entropy H0, on samples (<= ~3 MiB per stream,
three segments each: head / middle / tail of the payload).

## Measurement (samples, pooled-segment histograms and bigram counts)

| Stream | Alphabet | N (symbols) | H0 | H1 full-context | H1 class-16 | H1 class-32 | Gain (full) |
|---|---|---|---|---|---|---|---|
| int8 codes (int8g512 payload) | byte | 2,914,864 | 7.1736 | 7.1429 (56,316 cells) | 7.1599 | 7.1578 | **0.0307 bits/sym** |
| int4-g64 codes (packed payload) | nibble | 6,291,456 | 3.4952 | 3.4942 (225 cells) | — | — | **0.0010 bits/sym** |
| bcq served-artefact file | byte | 2,790,209 | 7.8042 | 7.6060 (61,632 cells) | 7.7476 | 7.7256 | 0.1982 bits/sym |

Sample H0 values track the full-stream pooled figures from the Entropy
results (int4 nibbles 3.4944 full vs 3.4952 sample; bcq 7.8024 vs
7.8042). The int8 sample H0 (7.1736) sits below the full-stream pooled
7.3194 — segment composition differs; the H1-vs-H0 comparison is
within-sample and unaffected.

## Break-even: the context tables are not free

An order-1 static coder stores one scaled frequency table per context
per chunk, (K-1) u16 each, counted in stored bytes (programme counting
rules). At ENT1 chunking (1,048,576 symbols/chunk), table cost in
bits/symbol vs measured gain:

| Design | Table bytes/chunk | Cost (bits/sym) | Gain (bits/sym) | Net |
|---|---|---|---|---|
| nibble, full 16 contexts | 480 | 0.0037 | 0.0010 | **-0.0027 — loses** |
| byte, full 256 contexts | 130,560 | 0.996 | 0.0307 | **loses ~32x** |
| byte, 16 classes (prev>>4) | 8,160 | 0.0623 | 0.0137 | **loses** |
| byte, 32 classes (prev>>3) | 16,320 | 0.1245 | 0.0158 | **loses** |

Every order-1 design point loses on the streams the pipeline actually
codes. The quantised code streams are, to measurement precision,
memoryless at lag 1: the quantiser has already extracted the local
structure, and what remains is the entropy ENT1 already codes.

The bcq file is the one apparent exception (gain 0.1982 bits/sym,
full-context) — but the bcq is the legacy served container, not a
pipeline entropy input; its lag-1 structure is container layout
(repeated per-block headers/scales), not weight-stream structure, and
even there the full-context table cost (0.996 bits/sym at 1M-symbol
chunks) exceeds the gain unless chunks grow ~8x, for a ~0.9% effect on
a stream the programme is replacing. Recorded as a footnote, not a
build reason.

## Verdict

**H1 ~= H0 on the pipeline streams. ENT2 (the order-1 coder) is NOT
BUILT.** This is a measured stop, per the study design: a "no
headroom" result is the deliverable. The design that would have been
built, for the record: ENT2 = ENT1 chunking and range core, per-chunk
order-0 table for the first symbol, then per-context-class tables
selected by the previous symbol (nibble: full 16 contexts; byte:
class contexts), all tables stored and counted — the arithmetic above
is exactly its cost model, and it loses.

**Consequence for the programme:** after ENT1, there is no more
lossless-coding headroom in these streams at order 0 or order 1.
Further stored-density gains must lower the stream entropy itself at
equal capability — that is a quantisation-side property (scale rule,
outlier handling, group structure), not a coding-side one. This is
the same conclusion the Entropy results stated from the floor side;
the order-1 measurement closes the one door it left open.
