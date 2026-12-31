# Density Engine 5 — ENTROPY: Results

Branch `density/entropy` · Commits `4598e7b` (design) → `095aad9` (coder)
Gate **G-D1** · Claim type **(a) LOSSLESS only**
Run artefacts + logs: `/root/cordon-diagnosis/runs/engines/density-entropy/`
Recovery: `/root/cordon-diagnosis/runs/engines/RECOVERY-DENSITY-ENTROPY.md`

## The one-sentence doctrine, stated plainly

**Entropy preserves exactly what quantisation left — no more, no less.**
ENT1 is lossless over its input: it cannot improve a lossy artefact's
capability, recover a single bit quantisation discarded, or launder an
upstream (b) artefact into an (a) claim. Every number below is a storage
number. Capability numbers belong to the artefacts' own programmes and
the Ratchet Guardian; this engine has none to make.

## What was built

`tools/density/entropy/` (`entropy_lib.cor` + `entropy.cor`), pure Cordon:
an order-0 static range coder over quantised symbol streams, chunked at
1,048,576 symbols with per-chunk histograms (frequencies scaled to
TOT=16384, min 1, table stored as (K−1) u16 — the discipline proven in
`runtime/c1000.cor`, extended from its 65,535-byte streams to artefact
scale). Two alphabets: byte (K=256) and nibble, low-first (K=16), plus an
estimate-driven `auto`. The ENT1 container (91 B header incl. the source
sha256; per-chunk table + length + coded bytes) counts **every** byte —
header, tables, lengths — in the stored size.

Correctness evidence, in order:
- In-tool known-answer selftest: **17/17 PASS** (empty, single byte,
  constant, text, 100k LCG random, skewed, nibble-peaked, chunk
  boundaries in both modes).
- **Independent cross-check:** a second, from-spec decoder (run-dir
  scratch Python, not landed) decoded the Cordon encoder's output
  bit-exact in both modes over multi-chunk streams.
- Every artefact below: decode → sha256 == source sha256. **BIT-EXACT.**

## G-D1 — per-artefact results (19,692,080 params throughout)

| Artefact | Before (stored B) | ENT1 (stored B) | Params/byte before → after | Round-trip |
|---|---|---|---|---|
| INT8 served artefact `weights.bcq` (whole file) | 20,616,001 | **20,125,691** (byte) · 20,184,932 (nibble) | 0.9552 → **0.9785** | BIT-EXACT, both modes |
| int8g512-g512 `.pkq` (hdr+scales+payload) | 18,293,655 (DEFLATE payload) | **18,176,335** (byte payload 18,022,423) | 1.0765 → **1.0834** | BIT-EXACT |
| int4clip-g32 `.pkq` | 11,441,007 (DEFLATE payload) | **11,374,901** (nibble payload 8,913,325) | 1.7212 → **1.7312** | BIT-EXACT, both modes |
| int4clip-g64 `.pkq` | 9,919,882 (DEFLATE payload) | **9,835,997** (nibble payload 8,605,177) | 1.9851 → **2.0020** | BIT-EXACT, both modes |

Against the running programme's own entropy layer (zlib DEFLATE inside
`.pkq`), ENT1's coded payload is smaller on every variant: −117,320 B
(−0.65%) on int8g512, −66,106 B (−0.74%) on int4clip-g32, −83,885 B
(−0.97%) on int4clip-g64. On the served INT8 artefact the win is larger
in relative terms (490,310 B, −2.38%) because the bcq file's own coding
leaves slightly more order-0 headroom — and only that much: see the floor.

Composed `.pkq` totals count the pkq's own 64 B header and its raw f32
scales unchanged, with the DEFLATE payload replaced by the ENT1 file.
Scales are not ENT1's to code in this composition (they are the
quantiser's metadata, counted raw in both columns).

## The entropy floor of these weight streams (the binding measurement)

Zero-order entropy H0 measured per stream (pooled; chunked means are
within 0.01 bits of pooled on every stream):

| Stream | Alphabet | H0 (bits/symbol) | % of raw width | Floor bytes (chunked H0) | ENT1 coded | Over floor |
|---|---|---|---|---|---|---|
| `weights.bcq` file | byte | 7.8024 | 97.5% | 20,101,175 | 20,125,691 | +0.122% |
| int8g512 codes | byte | 7.3194 | 91.5% | 18,000,378 | 18,022,423 | +0.123% |
| int4clip-g32 codes | nibble | 3.6193 | 90.5% | 8,907,956 | 8,913,325 | +0.060% |
| int4clip-g64 codes | nibble | 3.4944 | 87.4% | 8,599,863 | 8,605,177 | +0.062% |

**This is the ceiling every stored-weight scheme faces** (programme
doctrine §1): an order-0 coder cannot store these streams below
N·H0/8 + model cost, and ENT1 already sits within 0.06–0.13% of that
bound on every artefact — the coder is not the bottleneck; the symbol
streams' entropy is. What little room remains on the storage side is
higher-order structure (context modelling across positions, bounded by
the streams' true entropy rate, unmeasured here). Everything beyond the
floor is not storage at all — it is generation or paging, and must be
labelled and counted as such.

## Speed and footprint (measured, `modula-agent-run` + `/usr/bin/time -v`)

| Operation | Stream | Wall | Rate | Peak RSS |
|---|---|---|---|---|
| encode (byte) | weights.bcq, 20.62 MB | 3.57 s | 5.8 MB/s | 442 MB |
| decode (verify) | weights.bcq | 4.30 s | 4.8 MB/s | 596 MB |
| encode (byte) | int8g512 payload, 19.69 MB | 2.63 s | 7.5 MB/s | 435 MB |
| encode (nibble) | int4clip-g32 payload, 9.85 MB | 2.07 s | 4.8 MB/s | 249 MB |
| decode | int4clip-g64 payload, 9.85 MB | 2.63 s | 3.7 MB/s | 269 MB |

RSS is a research-tool footprint (whole streams materialised as i64
arrays, 8 B/symbol in memory); it is reported, not hidden, and is not a
serving figure.

## Not covered, stated plainly

- The scale programme's int4clip-g128, int2mean-g64 and int1mean-g64
  variants had not landed when these runs were made (its driver was
  still mid-battery). The composition is mechanical — ENT1 applies to
  their payloads unchanged — but no number for them is claimed here.
- No Dictionary output existed at run time; G-D1's Dictionary clause is
  owed when that engine lands an artefact.
- Compliance on the final tree: **COMPLIANCE: PASS** (log in run dir).
- Nothing here touches the served artefact or the lineage; all coded
  files are experiment copies in the run dir.


## Addendum (2026-12-31, G-D4 composition run) — int4clip-g128 payload

The owed item above is now measured. ENT1 on the scale programme's
int4clip-g128 payload (run dir pkq-int4clip-g128/): payload 9,846,040 B
-> ENT1 nibble 8,316,309 B (byte mode 8,322,105 B); round-trip sha256
verified. Full ENT1 form (pkq prefix 615,444 B + coded payload) =
8,931,753 B = 2.2047 params/byte, vs the deflated form 9,039,564 B =
2.1784 params/byte. The candidate remains REJECTED (Ratchet Guardian,
2026-12-31T02:24:58Z: battery 0/50, held-out NLL delta +3.12). This
figure exists for ledger completeness and must never be quoted
without the rejection beside it. Full record:
docs/v1/DENSITY-COMPOSITION-RESULTS.md section 6.
