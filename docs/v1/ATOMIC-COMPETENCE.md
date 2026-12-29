# Atomic Competence Programme — Cordon One

**Governed by Andrei's decision, 2026-12-29 21:54 GMT.** The V2 curriculum
gate FAILED (docs/v1/V2-CURRICULUM-GATE.md, commit c2b4d76): fit 20.0%,
variations 14.5% with six zero families, abstention 65.0%. Format was
mastered (500/500 EOS-clean) and code transferred (15/15 trained, 8/16
unseen shapes), but atomic arithmetic inside traces was wrong step after
step (`8 * 42 = 328`, `69 - 42 = 32`). This programme is the ordered
response: teach the operations, not the answers.

**AKI note (product context).** Exact arithmetic remains available through
AKI execution in the actual product. This programme is about the model's
own neural competence — whether Cordon can itself carry out digit-level
procedures — not about the product's ability to answer arithmetic
questions, which AKI already covers.

## 1. Design (committed before any training; the bars below are pre-stated)

### 1.1 Operations, not answers

Cordon must not memorise thousands of multiplication answers. It learns
reusable operations — the algorithms over digits — from which the four
operations are built. Every curriculum item is a worked digit-level
procedure (column narration in the house think/answer format), generated
procedurally and verified by an independent closed-form recomputation plus
an audit of every equation stated in the trace
(`tools/atomic/atomic_gen.py`). Roughly half of each pool is traced, half
direct-answer, matching the house style the gate run proved the model can
format.

| Operation | L1 | L2 | L3 |
|---|---|---|---|
| pv — place value | 2-digit decompose / digit value / expand | 3-digit | 4–5-digit |
| cmp — comparison | 2-digit, shared-prefix chains | 3-digit | 4-digit + equality traps |
| carry — addition | ≤1 carry, 2d+2d | multi-carry, 3d+2d | 3–4-digit, cascades |
| borrow — subtraction | single borrow, 2d−2d | 3d−2d | borrow across zero, double borrows |
| muld — multiplication | 2d×1d distributive (≤10% pure table atoms) | 3d×1d | 2d×2d partial products |
| chain — composition | two-step chains of atoms | long division assembled from atoms | — (2 levels) |

The 81-fact times table appears only as the atom inside the distributive
procedure (≤10% of muld L1) — it is the operation's atom, not an answer
table. Light word skins appear at L2+; training names and generalisation
names are disjoint pools.

### 1.2 Micro-gates — sealed before training, bars stated in advance

For every (operation, level): a fit set of 60 items sampled from the stage
pool and a generalisation set of 60 items drawn from a fresh seed with
operand-disjoint parameters (excluded by params key, not by hope). Sets
are sealed (sha256) before the stage trains and contamination-diffed
against the V2 gate sets and the sealed certification forms via ACE's
`ace_diff` before every burst. The diff applies to the programme's NEW
atomic content. The code-maintenance rows in each mix are the gate's own
training rows reused verbatim (provenance asserted row-by-row in the
driver): their structure ids overlap the gate's code eval rows because
the gate itself trained and tested those structures, so the code probes
here are regression measurements under the gate's own protocol — never
fresh generalisation claims.

- **Advance bar: fit ≥ 95% AND generalisation ≥ 90%.** Fit alone is never
  competence; unseen-operand generalisation is the only currency.
- **Code preservation bar (every stage): code-fit ≥ 13/15 and code-var
  ≥ 6/16** (gate baseline 15/15, 8/16), measured on slices of the gate's
  own sealed code rows.
- **Regression flag:** any previously mastered operation/level scoring
  generalisation < 80% at a later stage is flagged in this document.
- **Stress rule:** a failed level gets exactly one stress burst (more
  steps, lower LR, less maintenance dilution), launched from the
  canonical head (the last approved checkpoint). Failed attempts never
  become parents (see §1.4).
- **Programme stop rule (Andrei's):** if pv, carry, borrow or muld fails
  at L1 or L2 after its stress burst, or the budget is exhausted before
  chain, the programme STOPS changing datasets. The deliverable then
  becomes the number-representation and architecture investigation
  (§5 placeholder), designed as measured experiments.

### 1.3 Mix and budget

Each stage mix: 70% current operation/level pool, 20% maintenance drawn
from previously mastered pools, 10% code maintenance drawn from the gate
run's own code training rows. Training uses ACE's `burst` primitive
(verified checkpoints, Adam state carried, LR capped at 2e-4, durable
manifest + lineage cursor per burst). Attempt 1: 800 steps at LR 1.5e-4;
stress: 1,000 steps at LR 1e-4; 16 sequences/step — about 1.15M tokens
per burst, inside the gate run's class (2,400 steps / 3.63M tokens) per
run and far below any scale run. Lineage root: the V2 gate checkpoint
s2400 (hash-verified). No 60M-token run. No scale run of any kind.

### 1.4 Lineage rule (Andrei, corrected 2026-12-29 22:15)

Every burst checkpoint is **EXPERIMENTAL by default** — kept, labelled,
fully evidenced, and never a parent. "No regression" is not advancement:
a candidate that scores the same before and after a burst has earned
nothing by merely not regressing. (The ACE proof-of-loop made this
concrete: 2/240 → 2/240 across a burst whose fitted-mix loss fell
1.53 → 0.20 — fit without learning, exposed early by the instrument
instead of after a long run. The ACE iteration checkpoint `f7d360c8` is
accordingly classified **EXPERIMENTAL, not canonical**.)

The canonical lineage advances only when **both** hold:

1. **Demonstrated improvement** — the candidate passes both micro-gate
   bars (fit ≥ 95%, generalisation ≥ 90%) **and** its unseen-operand
   generalisation beats the parent head's score on the same sealed set
   by at least 10 points; and
2. **Approval** — an explicit, recorded approval (the driver's
   `approve` command, run as a governed act with the approver named).

Advancement is never an automatic loop outcome: when a candidate earns
eligibility, the driver stops and waits with the candidate labelled
EXPERIMENTAL and `pending_approval` recorded in the run state.
Quarantine is reserved for regressions — a candidate that breaks the
code-preservation bar or a previously mastered level's regression bar
is quarantined, as before. A non-regressing failure stays experimental:
kept and evidenced, parent to nothing.

## 2. Baseline (s2400, before atomic training)

Unseen-operand generalisation of the lineage root (V2 gate checkpoint
s2400) on the sealed atomic gen sets — 8 hits in 1,020 items (0.8%):

| Operation | L1 | L2 | L3 |
|---|---|---|---|
| pv | 2/60 | 0/60 | 1/60 |
| cmp | 3/60 | 1/60 | 0/60 |
| carry | 0/60 | 0/60 | 0/60 |
| borrow | 0/60 | 0/60 | 0/60 |
| muld | 0/60 | 0/60 | 0/60 |
| chain | 0/60 | 1/60 | — |

Code probes reproduce the gate exactly (fit 15/15, var 8/16), validating
the probe slices. Unedited baseline output samples — the model imitates
trace shapes while the arithmetic inside is wrong, the gate's diagnosis
in miniature:

- carry: `<|think|>111 + 1100 = 4111. 4111 + 10 = 4111. 4111 + 1 = 4111.<|answer|>4111`
- carry: `<|think|>714 + 700 = 1114. 1114 + 90 = 1204. 1204 + 9 = 1204.<|answer|>1204`
- muld: `<|think|>900 * 4 = 3600. 30 * 4 = 120. 3600 + 120 = 3620. 3 * 4 = 12. 3620 + 12 = 3622.<|answer|>3622`
- pv (direct): `<|answer|>165` / `<|answer|>176` — bare wrong numbers, no procedure.

## 3. Per-stage results

_To be filled per stage, unedited samples leading._

## 4. Budget accounting

_To be filled at completion._

## 5. Verdict and path

_Either the success path toward a re-run of the full V2 gate, or — if the
stop rule triggers — the representation/architecture investigation:
BPE-768 digit tokenisation vs place value; digit-per-token vs merged
tokens; explicit place-value encodings; positional representation; config
capacity for digit-state tracking — as measured experiments, not another
curriculum._
