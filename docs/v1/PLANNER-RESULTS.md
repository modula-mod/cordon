# Planner (Engine 2) — Results

Status: EXPERIMENTAL. Branch engines/planner. Design:
docs/v1/PLANNER.md. Recovery record:
runs/engines/RECOVERY-PLANNER.md. Fixtures:
tools/planner/planner_fixtures.md.

## What was built

A symbolic plan layer over Stage 1's learned selector, in
tools/planner/planner_lib.cor + tools/planner/planner.cor
(Cordon only; bundle check passes, 307 declarations):

- Decomposition: a request is split into an ordered subgoal list
  by a grammar over clause boundaries, register-declaration
  drops, blank-equation rewrites and step-start cues
  (PLANNER.md section 2).
- Registers: each completed step commits a named register S<k>
  holding value, text, op, args, phrase, evidence bundle and
  Bleed mark — committed ONLY when ctrl_bleed_check returns
  PROVEN for the step's own claim. Substitution into later steps
  reads PROVEN registers only; a guard counts a premise-rule
  violation if a non-PROVEN value is ever consumed (structurally
  unreachable; the counter is the tripwire), and a post-hoc
  audit re-verifies every committed register of every completed
  plan.
- Search: per step, one teacher-forced forward; the four trained
  OP classes are tried in descending head probability, each
  bound by Stage 1's binder branches; a candidate is accepted
  only if it binds, executes (ctrl_exec) and Bleed-checks
  PROVEN. Depth-first backtracking on hard failure (abstain,
  bind failure, execution failure, CONTRADICTED). Per-item
  forward budget 24. Tau is never relaxed and marks are never
  upgraded.
- Modes: planner (decomposition + search), greedy
  (decomposition only, the ablation), fixed (Stage 1's two-cycle
  mechanism generalised to N cycles), router and oracle (Stage 1
  comparators), neural-only (the frozen A2a checkpoint's free
  generation on the raw prompts, its own column).

## Divergence note (Stage 1 snapshot vs working copy)

The committed Stage 1 snapshot at 55285ea passes an EMPTY
completion to ctrl_forward_feats in its live paths. The heads
were trained on features extracted WITH completions present, so
empty-completion features are off-distribution: the committed
evalcomp scores learned c1op 0/60 on the sealed set (below
chance), while Stage 1's uncommitted working binary — which
passes "0" as the completion — scores c1op 4/60 on identical
inputs (same model, heads, set; both verified here). The
Planner adopts the non-empty-completion convention for live
forwards (an inference-call convention in the Planner's own
copies; Stage 1 code untouched). The first planner matrix run,
measured on the broken feature path, is superseded by the runs
below and is recorded in the recovery record. Stage 1's working
copy also carries the cycle-2 binding sentinel fix noted in
PLANNER.md section 4 and different head-training
hyperparameters; neither is the Planner's to chase. At
integration, the Planner's convention must be re-checked
against whatever Stage 1 commits.

## Harness validation

- Oracle mode scores 60/60 on both sets; router mode scores
  30/60 on the two-step set — both identical to Stage 1's own
  evalcomp artefact.
- Fixed mode (Stage 1's learned two-cycle, this harness)
  reproduces Stage 1's binary exactly on the two-step set:
  step-1 sel 4/60, bind 2/60; step-2 sel 5/60, bind 0/60;
  final 0/60.
- Decomposition plan-length: 60/60 on both sets.

## Two-step sealed set (60 items, G1-G10)

| mode | final | covered | uncovered | step-1 sel/bind | step-2 sel/bind |
|---|---|---|---|---|---|
| oracle | 60/60 | 36/36 | 24/24 | 60/60 | 60/60 |
| router | 30/60 | 24/36 | 6/24 | 24/24 | 60/24 |
| fixed (learned baseline) | 0/60 | 0/36 | 0/24 | 4/2 | 5/0 |
| greedy (decomp only) | 0/60 | 0/36 | 0/24 | 30/23 | 7/0 |
| planner | 1/60 | 1/36 | 0/24 | 32/25 | 19/0 |
| neural-only | 1/60 | — | — | — | — |

Planner: premise-rule violations 0; recovered items 22;
forwards 120 (2 per item); failures classified binding 21,
selection 38, none unclassified.

The single planner success (idx 42) is a coincidence of two
errors and is NOT evidence of composition: its trace (below,
third example family) shows step 1 selecting the wrong
operation whose result happens to share the ones digit the
second step reads. Reported because the final-answer count is
what it is; the per-step columns tell the true story.

## Three-step set (60 items, T1-T10; sealed before first use)

| mode | final | covered | uncovered | sel s1/s2/s3 | bind s1/s2/s3 |
|---|---|---|---|---|---|
| oracle | 60/60 | 42/42 | 18/18 | 60/60/60 | 60/60/60 |
| router | 33/60 | 26/42 | 7/18 | 18/60/54 | 18/24/32 |
| fixed | 1/60 | 1/42 | 0/18 | 16/16/24 | 1/0/0 |
| greedy | 17/60 | 11/42 | 6/18 | 50/25/34 | 35/2/2 |
| planner | 20/60 | 14/42 | 6/18 | 51/28/60 | 36/2/2 |
| neural-only | 5/60 | — | — | — | — |

Planner: premise-rule violations 0; recovered items 12;
forwards 180 (3 per item); failures classified binding 24,
selection 16, none unclassified. Per-step selection/binding are
scored on each item's final recorded path against the labelled
chain (sentinel-aware binding), denominator all 60 items.

Planner finals by family: T2 6/6, T8 6/6, T10 6/6, T9 2/6,
T1/T3/T4/T5/T6/T7 0/6. The pattern is exact: families whose
final step reads only the ONES digit of the intermediate value
succeed, because the learned NUM binder preserves the ones
digit while misreading tens and truncating 3-digit values;
families whose correctness needs the exact intermediate value
fail at binding.

## Example traces (unedited rows from the trace TSVs)

Columns: idx, family, mode, final, steps predicted/labelled,
forwards, recovered, failure class, per-step
op,a1,a2,mark,sel,bind.

SUCCESS — three-step, every step selected and bound correctly
(comp3 idx 38, T9; prompt: "53 = ___ + 0. What number belongs
in the blank? In the number you get, what is the value of the
tens digit? What number is that value + 63?"; expected 113 =
53 -> tens value 50 -> 50 + 63):

    38	T9	planner	1	3	3	3	0	-	5,53,0,PROVEN,1,1;1,53,1,PROVEN,1,1;3,50,63,PROVEN,1,1

BACKTRACK — recovered item scored correct, with its flaw
visible in its own trace (comp3 idx 39, T10; prompt: "In the
number 41, which digit is in the ones place? The total is a
blank plus 0. What number belongs in the blank? In the number
you get, what is the value of the ones digit?"; expected 1).
The search backtracked (recovered=1) and the final register
holds the expected value, but the recorded path reaches it
through a wrongly-selected, misbound second step (ASSEMBLE
11+90) whose ones-place value coincides with the answer:

    39	T10	planner	1	3	3	3	1	-	0,41,0,PROVEN,1,1;3,11,90,PROVEN,0,0;1,11,0,PROVEN,1,0

HONEST FAILURE — binding wall at the first step (comp idx 0,
G1; prompt: "What number is 98 + 86? How many tens are in the
result?"; expected 8). Step 1 selects ASSEMBLE correctly but
binds the second operand as 6 instead of 86 (the NUM decode
drops the tens digit), executes 98 + 6 PROVEN, and the plan
completes with a wrong value; classified binding:

    0	G1	planner	0	2	2	2	0	binding	3,98,6,PROVEN,1,0;3,14,0,PROVEN,0,0

The coincidental two-step success (comp idx 42, G3; prompt:
"98 = ___ + 60. How many ones are in the missing number?";
expected 8). Step 1 selects ASSEMBLE instead of MISSING_PART
(158 instead of 38); step 2 misreads 158 as 58 and reads its
ones digit — 8, the expected answer, because 98+60 and 98-60
share a ones digit here:

    42	G3	planner	1	2	2	2	0	-	3,98,60,PROVEN,0,0;0,58,0,PROVEN,1,0

## Diagnosis

The plan layer works: decomposition is exact (plan-length
60/60 on both sets), registers never carried an unproven value
(0 violations across all 600 mode-item runs, audit included),
and backtracking measurably lifts selection (two-step step-2
selection 19/60 vs greedy 7/60 and fixed 5/60; three-step
finals 20 vs greedy 17 and fixed 1). Search cannot fix
BINDING: the learned NUM decode misreads substituted operands
— 86 read as 6, 158 as 58, 104 as 14; 3-digit intermediates
are truncated to two digits and 1-digit intermediates often
have no span at all. Step-2 binding is 0/60 in every learned
mode on the two-step set, including Stage 1's own binary.
Wrong-but-executable selections are likewise invisible to the
search by design (registered in PLANNER.md section 3): each
step's claim is locally PROVEN even when the plan is wrong.

The symbolic router out-scores the planner (30/60 and 33/60)
because it binds by parsing the text directly and never faces
the learned binder's wall. That is the honest comparison: the
planner's deficit is located in Stage 1's learned binder, not
in the plan layer — with label binding the same machinery
scores at the oracle ceiling (60/60 both sets).

## Gate G2 — verdict by bar

- Premise-rule violations = 0: PASS (every mode, both sets,
  post-hoc audit included).
- Two-step planner final >= Stage 1 two-cycle learned
  baseline: PASS on the letter (1/60 vs 0/60) — with the
  disclosed caveat that the one success is a two-error
  coincidence; the substantive two-step signal is selection
  recovery against a 0/60 binding wall.
- Three-step planner final >= 2x neural-only on the same
  items: PASS (20/60 vs 5/60, 4x).
- Three-step planner final > router chains: FAIL (20/60 vs
  33/60).

Overall: G2 is NOT fully passed. The Planner is built to spec
and its premise discipline is exact, but end-to-end learned
composition still loses to the symbolic router until the
learned binder can read substituted operands. Recommended at
integration: re-measure this engine unchanged when Stage 1's
binder or its committed fixes land; do not tune the Planner
against these sets.
