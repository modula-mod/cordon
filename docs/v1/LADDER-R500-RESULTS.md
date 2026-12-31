# E-R500 — rung 500, Track B (widened corpus + ×10 budget) — results

Spec: `PANDORA-100K-LADDER.md` §8.3. Branch `density/ladder-r500`.
Recovery record: `/root/cordon-diagnosis/runs/RECOVERY-LADDER-R100-R500.md`.
All artefacts are Ratchet Guardian CANDIDATES; nothing is promoted by
this document (§9). Tooling: `pandora/pandora_v11_r500_cli.cor` (this
branch) — the original probe generator and corpus rhythm copied
verbatim (renamed `r500_*`) so the sealed line stays byte-comparable
with v11; compiled against the estate's v11 sources.

## Verdict: NOT ADVANCE — rung 500 recorded HOLD (the spec's KILL clause)

The widened battery exposed exactly what it was built to expose: the
sealed 80-item total *holds and even improves* (22/80) while three of
the four new reasoning families are **not acquired at all** — their
train-split (seen) scores are 3/20, 1/20 and 1/20, i.e. the model does
not learn these family types at this scale and budget, on either
split — and the sealed arithmetic profile sits at 0/20 against v11's
recorded 1/20 while the total holds. Per the pre-registered rule,
rung 500 is recorded **HOLD pending mechanism change**, and the
widened battery becomes the standing instrument before any re-attempt
(the battery gets fixed first — it is now the gate, not the 80-item
line).

## Substrate identification (the v11 500-ppb tier)

The recorded tier (104,684 B, 521.9 logical p/B, 20/80 unseen
1/9/9/1) does not uniquely determine its CLI tuple: the logical count
pins (L=4, D=256, MLP=512, E=34) = 54,632,720 at H=4 gates, and the
byte equation admits no H=4 solution and 169 H=1 solutions. Chosen
substrate, verified empirically at 600 steps on the original corpus:

`L=4 D=256 H=1 MLP=512 r_emb=16 r_tt_max=4 E=34 K_top=2 r_spec=1
r_router=10 ra_init=1 rt_init=3 K_patch=255, adaptive=0`

→ **bytes = 104,684 exactly**, logical 54,629,636 (H=1 gate term),
**521.85 p/B**, seen 22/80, unseen **18/80 (0/9/9/0)** vs the recorded
20/80 (1/9/9/1): a two-item residual (one arith, one cor) that the
surviving records cannot resolve. Alternatives measured and rejected:
adaptive=1 same inits (rt drifts to [4,4,1,3]; 106,996 B; 18/80);
ra_init=2/rt_init=3 adaptive=1 (442.8 p/B); ra_init=1/rt_init=2
adaptive=1 (644.9 p/B, 14/80); K_patch=256 (104,692 B — the recorded
artefact holds one fewer 8-byte patch entry). This identification
limit is stated, not papered over: the substrate is the tier in
bytes, density and family shape.

## The widened corpus (registered change ii)

Four new families, disjoint by construction (operand ranges,
templates, variable names), admitted only through the Gate-0 union
proof — **train=480, unseen=160, overlap=0** (printed by both the
train and eval paths):

- fam 4 `div2step`: exact division + two-step add-subtract (`CALC`)
- fam 5 `logic4`: four-variable logic, template-disjoint splits (`LOGIC4`)
- fam 6 `maxmin3`: MAX/MIN of three distinct operands (`MAX3`/`MIN3`)
- fam 7 `cor2`: two-variable state tracking (`COR2`)

The original 80 unseen items (seed 99011) remain SEALED as the
comparability line; the widened battery reports them separately.
Corpus: 67,452 tokens (original 28,800) under the original rhythm
(4 rounds, prose snippet every 4 probes, answer weight 3.0).

## The run (registered changes i + ii, nothing else)

Train: 6,000 steps (×10), wide corpus, substrate config.
`bytes=104684 log_params=54629636 ppb=521.85 last_loss=0.6969
patches=255 corpus_tokens=67452 time_s=588`

Eval (eval-wide; tamper REJECTED; overlap=0):

```
bytes=104684 ppb=521.8527759734056 ho_nll=3.1959 tok_s=1771.6 VmHWM_MB=8.20
SEALED unseen=22/80 arith=0/20 logic=12/20 cmp=9/20 cor=1/20 seen=22/80
WIDE   unseen=10/80 div2step=0/20 logic4=10/20 maxmin3=0/20 cor2=0/20
       seen=20/80 div2step_seen=3/20 logic4_seen=15/20
       maxmin3_seen=1/20 cor2_seen=1/20
```

(tok_s measured on the shared box under parallel load; v11's recorded
3,241 was measured idle. RAM is the process's own peak: 8.20 MB.)

### Pre-registered bars vs outcome

| Bar | Required | Measured | |
|---|---|---|---|
| Density | ≥ 500 logical p/B | 521.85 | PASS |
| Sealed unseen | ≥ 20/80 | 22/80 | PASS |
| Sealed family profile | ≥ v11 (1/9/9/1) | 0/12/9/1 | FAIL (arith) |
| New families | each ≥1/20 unseen with seen ≥10/20 | logic4 10/20 (seen 15) only | FAIL (3 of 4) |
| RAM | ≤ 16 MB | 8.20 MB | PASS |
| Decode | ≥ 1,000 tok/s | 1,771 (loaded box) | PASS |

## Rung-1,000 probe (measurement, not a claim)

Same substrate family at E=130, widened corpus, 6,000 steps:
`bytes=222956 log_params=205722884 ppb=922.71` — below the 1,000
line on this substrate family (v11's recorded 1,140.8 artefact at
180,332 B came from a configuration the surviving records do not
uniquely determine either). Sealed 21/80 (0/12/9/0), wide unseen
10/80 with the identical shape (logic4 10/20; the other three new
families 0/20, seen ≤2/20), ho_nll 3.1868, RAM 8.88 MB, tok_s 1,875
(loaded box). ~2.1× the bytes and 3.8× the experts bought no breadth.

## Unedited samples (greedy, verbatim; wide-x10 artefact)

```
CALC 54+73= => 52 [expected 127]        COR let p=16; p=p+4; p=> => 18 [expected 20]
CALC 75-45= => 25 [expected 30]         COR let p=17; p=p-9; p=> => 18 [expected 8]
CALC 10*3= => 22 [expected 30]          CALC 220/11= => 13 [expected 20]
LOGIC (T OR T) AND NOT F= => T [T]      CALC 79+82-40= => 43 [expected 121]
LOGIC NOT (T OR T)= => F [F]            MAX3 118,75,79= => 56 [expected 118]
CMP 67>83? => T [expected F]            MIN3 115,114,110= => 10 [expected 110]
CMP 81>72? => T [T]                     COR2 let p=53; let q=33; p=p+q; p=> => 18 [expected 86]
LOGIC4 (F OR F) AND (F OR NOT F)= => T [expected F]
```

The pattern is the result in miniature: output *format* is perfect
everywhere; logic generalises; number-producing families answer with
plausible-shaped wrong values, and `COR2` collapses to a constant
attractor (`18`) regardless of operands.

## Counting summary (§3.2)

| Artefact | Stored B | Stored params (f16 values) | Resident (peak RSS) | Logical params | Logical p/B | Stored p/B |
|---|---:|---:|---:|---:|---:|---:|
| substrate 600 st | 104,684 | 51,284 | 8.74 MB | 54,629,636 | 521.85 | 0.4900 |
| wide ×10 | 104,684 | 51,284 | 8.20 MB | 54,629,636 | 521.85 | 0.4900 |
| r1k probe ×10 | 222,956 | 109,420 | 8.88 MB | 205,722,884 | 922.71 | 0.4907 |

Hidden-dependency audit (§3.6): the generator is the generic v11
runtime; all learned content is inside the `.pad11` files; probe
corpora are generated in-code from fixed seeds by generic code. No
artificial density (§3.7): every logical parameter participates in
the forward computation behind the measured scores (active params
4,297,988 at the 500 rung — the MoE sparsity is the architecture's
own, reported, not hidden); comparisons are at matched storage and
the architecture's own compute.

## What ×10 + widening bought — and what it did not

Bought: sealed total 18→22 (logic 9→12, cor 0→1), one genuine new
capability (logic4: 10/20 unseen from a standing start — a
within-family extension of an acquired skill), prose fit
(ho_nll 3.62→3.20). Not bought: acquisition of any new
number-producing family type, at either rung. Together with E-R100
Track B (×10 on the fixed corpus bought memorisation, unseen −1),
the two experiments bound the same ceiling from both sides: **at
this mechanism, neither more steps on the same distribution nor a
wider distribution of the same shape produces new capability types.**
Density is not the binding constraint at rung 500 — the artefact
holds 521.85 logical p/B with room to spare on both cost gates. The
constraint is the mechanism's ability to acquire new operation types
at all. That is a mechanism finding, and it is the deliverable.

## Guardian disposition

The wide-x10 artefact (104,684 B, 521.85 logical p/B, sha256 in the
recovery record) is recorded as a **REJECTED** candidate for rung-500
ADVANCE with this document as its evidence; rung 500 stands HOLD
pending mechanism change. Nothing is promoted; no artefact reaches
any user-facing surface (§9).
