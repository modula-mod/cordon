# Autonomy Gate Verification — 2026-12-29

Independent, read-only verification of the staged Cordon autonomous system
(`/root/cordon-autonomy`) and of the promotion machinery it is designed
around. Approved by Andrei 2026-12-29 20:03 GMT, under his standing order
that the autonomous learner stays paused until its promotion gates are
independently verified.

**Method and limits.** Files read, code paths traced, staged binaries
inspected (generated C++ sources and binary strings). Gate logic was
exercised only in disposable `/tmp` scratch directories, against scratch
registries and checkpoint copies, in ways that could not promote, train,
or write outside the scratch directory. The `learn` binary was never
executed in any mode. Nothing was installed, enabled, started, or
triggered. This verification concludes with starting nothing.

## Verdict summary

| Gate | As staged (`/root/cordon-autonomy`) | Current source (`cordon-one/first-useful`) |
|---|---|---|
| 2. Promotion | **FAIL** (staged govern) / loop itself has no promote path | **PASS** (govern v3, read + exercised) |
| 3. Regression | **FAIL** (demo gate measures the training pool; govern compares forgeable numbers) | **PASS** (blocked even with a valid key) |
| 4. Dataset isolation | **FAIL** (no isolation logic in the staged toolchain binary) | **PASS** (toolchain-enforced, no override) |
| 5. Blast radius | Contained: retired demo only; live preview unreachable | n/a |
| 6. Stoppability | Nothing self-starts or self-restarts; mid-cycle kill hazards named | n/a |

**Overall: the gates as staged are NOT trustworthy. Do not start the
staged binaries.** The staged artifacts predate every governance
hardening. The current source implements the gates correctly — verified
by reading and by exercise — but source verification is not artifact
verification: any future run must be rebuilt from current source and the
built artifacts re-verified. Defects D1–D5 are listed at the end.

## 1. Inventory — what is staged, and what would run

`/root/cordon-autonomy/` (all files dated 2026-12-26 12:44–12:45 GMT):

| File | What it is | sha256 (first 16) |
|---|---|---|
| `cordon` | toolchain binary | `fe212cf1579b9b45` |
| `learn` | compiled `learn_forever` loop | `761414f124119a85` |
| `govern` | compiled governance tool | `9587612971c54981` |
| `dataset` | corpus preparation tool | `991bba81b4f12b59` |
| `learn.cpp`, `govern.cpp`, `dataset.cpp` | generated C++ the binaries were built from | — |
| `decl.cor` | MediumLM declaration (vocab 768, 4 layers, width 128; train block 600 steps) | — |
| `current.cmodel` | resume checkpoint, 23.9 MB | `074e8e3b6f22a514` |
| `pool.txt` | training pool, 2.55 MB (prepared English-books corpus) | — |

There is **no systemd unit, no timer, and no cron entry** for this
system anywhere on the box, and no unit or script references the
directory. There is no `autonomy.log`, no `autonomy-state.txt`, no
`eval.txt`, and no intermediate artifacts (`next.cmodel`, `train_out.txt`)
in the directory: **the loop has never run a cycle in this directory.**

If the `learn` binary were executed in that directory, each cycle would:

1. **FEED** — download the next book from a fixed in-binary manifest of
   20 Project Gutenberg IDs, sanity-check it, prepare it with `./dataset`,
   and append it to `pool.txt` (whole-file rewrite).
2. **TRAIN** — `./cordon train decl.cor --data pool.txt --steps 150
   --resume current.cmodel --out next.cmodel --binary 1`.
3. **INTEGRITY** — SHA-256 of `next.cmodel` computed and logged.
4. **EVALUATE** — `./govern evaluate --ckpt next.cmodel --data pool.txt`;
   the first output token pair (`heldout <loss>`) is taken as the score.
5. **STAGE** — `cp next.cmodel current.cmodel` (unconditional once
   evaluation succeeds; see D4).
6. **PUBLISH** — only if the score beats the recorded `served` score:
   quantise to int8, copy to `/srv/cordon-chat/model.cmodel.new`, atomic
   `mv` into place, verify by re-hashing the live file.
7. Write `autonomy-state.txt` (book index, cycle, served score); sleep
   10–30 s; repeat forever. (`./learn once` runs a single cycle.)

**Staged-vs-source divergence (material).** The staged binaries do not
match any current checkout's sources. Every repo copy of
`learn_forever.cor` evaluates against a frozen `eval.txt` and sleeps 10 s;
the staged `learn` binary evaluates against **`pool.txt`** and contains
both `sleep 10` and `sleep 30`. The staged `govern` implements the
original Phase F semantics (see §2). The staged `cordon` binary contains
no dataset-isolation logic at all (see §4). The staged directory is a
snapshot of the system as it existed before the v1.5/v1.6/v1.8
governance work — not of the system as designed today.

## 2. Promotion gate

Three different things must not be conflated:

**(a) The loop itself — no production path (as designed).** The staged
`learn` binary's generated source contains zero occurrences of `propose`,
`promote`, or `registry`. Its only outward write is the demo model file.
It holds no approver key (no key file exists in the staged directory) and
no code path to `govern promote`. The channel separation claimed in the
source header is real in the binary.

**(b) The staged `govern` binary — FAIL.** It offers
`evaluate|propose|promote|rollback` with v1 semantics:

- The registry is an unsigned plain-text file; an entry is
  `entry <name> <ckpt-path> <loss> <status>` — a path and a number,
  recorded at propose time from a caller-chosen `--data` file.
- `promote` requires only `--approve-by <name>` — an **unauthenticated
  string**. No key, no signature, no chain (the generated source contains
  no HMAC and no SHA-256 use at all).
- `promote` never opens the checkpoint: no existence check, no hash, no
  re-measurement, no provenance. The byte-swap hole govern v3 was built
  to close is fully open, along with every hole v2 closed.

Exercised in a scratch directory: with no `--approve-by`, promotion is
blocked (rc 1). With `--approve-by LiterallyAnyone` and a hand-written
registry entry naming a **nonexistent** checkpoint with an invented
score of 2.500, the staged govern printed `PROMOTED cand heldout=2.5
(approved by LiterallyAnyone)` (rc 0). Anyone or anything able to run
this binary can promote anything, including phantom artifacts.

**(c) Current source `govern` (govern v3) — PASS.** `tools/govern.cor`
on `cordon-one/first-useful` is byte-identical to `main`. Its `promote`
requires, in order: a named approver **and** `--key`; the key's
fingerprint must match the registry's bound `keyfp`; the full HMAC chain
must verify in the same invocation; the entry must be `proposed`; the
checkpoint's `.prov` must exist and name the checkpoint's actual
SHA-256; the checkpoint's current SHA-256 must equal the `ckpt_sha`
recorded at proposal (byte binding); `--data` must hash-match the
proposal's `data_sha` **and** the pinned evalproto-1 heldout hash
(`1fbc3321…`); the artifact is then **re-measured**, and the measured
score must exactly equal the proposed score; the regression gate (§3)
is applied to the re-measured value; only then is an HMAC-signed,
hash-chained PROMOTE record appended, binding the provenance file's own
hash (`prov_sha`). `propose` itself refuses any evaluation corpus other
than the pinned heldout file and records `ckpt_sha` + `data_sha` from
its own measurement.

Exercised with a govern binary built from this branch's source, in a
scratch directory with scratch keys and checkpoint copies (reference
scores under evalproto-1: staged `current.cmodel` 4.8652634949796445;
the retired demo's int8 model 4.738291831554225):

| Test | Result |
|---|---|
| T1 propose measured against a non-protocol corpus | BLOCKED (data hash pin) |
| T2 propose the better artifact on the heldout corpus | PROPOSED, score recorded from govern's own measurement |
| T3 promote without `--key` | BLOCKED (cryptographic approval required) |
| T4 promote with key, checkpoint has no `.prov` | BLOCKED (provenance required) |
| T5 promote with key + `.prov` | PROMOTED (record 1, HMAC-chained; re-measurement matched exactly) |
| T6 promote a worse artifact (4.8653) with key + `.prov` | BLOCKED (regression gate) |
| T7 alter the artifact's bytes after proposal, then promote | BLOCKED (bytes changed since proposal) |
| T8 promote with a different key | BLOCKED (key fingerprint) |
| T9 `govern verify` on the resulting registry | OK — chain intact, artifact byte-check passed |
| T10 hand-edit an entry's recorded score to 1.0, then promote | BLOCKED (re-measured score does not match) |

One precision: as implemented, `promote` checks the `.prov`'s
`ckpt_sha256` field against the artifact and binds the `.prov` file's
hash into the signed record. It does not re-derive the provenance chain
beyond that. Provenance functions here as a completeness-and-binding
gate, which is what the design claims for it — no more.

## 3. Regression gate

**Staged loop — FAIL.** The publish decision compares `held` against
`served`, but as staged `held` is the candidate's loss **on its own
training pool** (`--data pool.txt`), measured by an evaluator that
labels any input file's loss "heldout". Training loss on the training
data is expected to fall as training continues, so the gate passes
nearly by construction; worse, the measuring stick itself changes every
cycle, because FEED appends a new book to the very file used for
scoring. The frozen-eval improvement gate described in the source
header does not exist in the staged binary.

**Staged govern — FAIL.** A regression check exists (`cand < base`,
blocked otherwise, including with an approver string), but both numbers
are unauthenticated text in an editable file, measured by the caller on
a caller-chosen corpus. A gate over forgeable numbers is not a gate
(see the §2(b) exercise).

**Current source — PASS.** In govern v3 the baseline is derived only
from signed PROMOTE records (the unsigned entry lines are explicitly
never consulted for state), the candidate is re-measured on the pinned
corpus at promotion time, and `!(measured < base)` blocks promotion
**before** any record is written — with a valid key and approver
present (exercised: T6). The lifecycle construct's production channel
likewise only ever proposes; promotion stays outside the process.

**Design finding (both generations) — D4.** The served/demo slot is
regression-gated; the **training lineage is not**. In `learn_forever`
(source and staged binary alike) `current.cmodel` is overwritten with
the new checkpoint before and regardless of the publish decision, and
the lifecycle runner's end-of-cycle state write likewise sets
`current` to the just-trained checkpoint unconditionally. A candidate
that regresses never reaches the demo — but every subsequent cycle
resumes from it. The demo cannot silently get worse; the lineage can.

## 4. Dataset isolation

**Current source — PASS (by reading).** The toolchain's train drivers
refuse the frozen evalproto-1 corpora before any training step:
`iso_violation()` combines the pinned corpus hashes with a normalised
containment check, and is called in the f64 train driver
(`compiler/cordon.cor`, "Dataset isolation, enforced by the toolchain
(v1.6)… **No flag overrides this**"), the TOKP1 packed-corpus loader,
and two further call sites covering the remaining drivers. The lifecycle
runner additionally pins its eval file by hash to one of the two frozen
corpora and refuses `data == eval` outright. The branch-built toolchain
binary contains the gate. This gate was verified by code reading and
binary inspection, not by executing a refusal: running `train` against
the eval corpus was outside this verification's safe modes (the check
precedes any training step in code order, so a refusal run would have
been safe in fact, but the reading is unambiguous and the exercise was
not needed).

**Staged toolchain — FAIL.** The staged `cordon` binary contains no
isolation strings and no isolation logic: nothing in the staged TRAIN
step would refuse evaluation data. Practical mitigation, stated for
accuracy: the loop's feed manifest is fixed in the binary and contains
neither eval book (PG 35 *The Time Machine* and PG 46 *A Christmas
Carol* are absent from the 20-ID list), and the staged `pool.txt` is
the prepared public-domain books corpus. The exposure is therefore
latent, not active — but the guarantee the doctrine claims ("evaluation
data can never be trained on") is a property of the current toolchain,
not of the staged one.

## 5. Blast radius

If started as staged, the loop would write only to:

- its own directory: `pool.txt` (grows by one book per cycle for 20
  cycles), `raw_next.txt`, `prep_next.txt`, `next.cmodel`,
  `current.cmodel`, `served_i8.cmodel`, `train_out.txt`, `eval_out.txt`,
  `autonomy.log`, `autonomy-state.txt`;
- `/srv/cordon-chat/model.cmodel` — the **retired** demo's model file,
  via an atomic `.new` + `mv` publish, hash-verified after the move.

It cannot reach the live preview: nothing in the binary references
`/srv/cordon-one/` or the preview's checkpoint directory, and
`cordon.modula.digital` routes (nginx → 127.0.0.1:18772 → 18771) to the
Cordon One preview, not to the old demo. The old demo
(`cordon-chat.service`, port 8791) is bound to localhost, routed by no
nginx vhost, and invokes its inference binary per request — so a
publish would change that retired demo's answers immediately, and
nothing public. The preview-refresh procedure's checks are not
bypassed; its directory is simply never written. No production Modula
paths, Pandora data, frozen V1 checkpoints, or DIMON state are
referenced anywhere in the staged binaries.

Resources: there is no unit and therefore no cgroup limit of its own;
the model is small (MediumLM, ~1M parameters, 150 steps/cycle), but the
duty cycle is near-continuous (train + evaluate per cycle, 10–30 s
pauses), it shares the box with production, and FEED makes an outbound
HTTPS fetch to gutenberg.org every cycle until the manifest is
exhausted.

## 6. Stoppability

Nothing about the staged system starts or restarts itself: no unit, no
timer, no cron, no supervisor. If the process dies, it stays dead.
Stopping it is killing the `learn` process; there is no softer stop
signal in the program.

Mid-cycle kill hazards, by reading:

- **Torn resume checkpoint.** STAGE uses a plain `cp` over
  `current.cmodel` (not temp-file + rename), and the next cycle's
  `--resume` performs no hash check on it. A kill mid-copy can leave a
  truncated checkpoint that the next start would resume from silently.
- **Corpus truncation.** FEED rewrites `pool.txt` as one whole-file
  write; a kill mid-write can truncate the training pool. (No eval data
  is at risk; the loss would be training state.)
- **Trusted state file.** The publish gate's baseline (`served`) is a
  plain line in `autonomy-state.txt`, read back on startup without
  verification. Anyone who can edit that file moves the gate.
- Benign: a kill after FEED but before the state write re-appends the
  same book on the next start (duplicated training data, no corruption).

## Defects

- **D1 (critical).** The staged loop evaluates candidates on their own
  training pool, not the frozen eval corpus; its improvement gate is
  meaningless as staged, and its yardstick changes every cycle.
- **D2 (critical).** The staged govern predates signed governance:
  unauthenticated approver string, unsigned editable registry, no byte
  binding, no re-measurement, no provenance. Exercised: a nonexistent
  checkpoint with an invented score was "promoted" under an arbitrary
  name.
- **D3 (major).** The staged toolchain binary has no dataset-isolation
  gate. Latent (fixed feed manifest, clean staged pool), but the
  doctrine's guarantee does not hold for the staged artifacts.
- **D4 (major, design — both generations).** The training lineage
  advances unconditionally each cycle; only the served slot is
  regression-gated. Future cycles resume from regressed checkpoints.
- **D5 (minor).** No service scaffolding: no unit, no resource limits,
  no supervision; the gate baseline lives in an unverified plain-text
  state file; resume performs no integrity check on `current.cmodel`.

## Overall verdict

**As staged: NOT VERIFIED — the gates are not trustworthy, because the
staged binaries are not the gated system.** They are a pre-hardening
snapshot whose one active quality gate scores candidates on their own
training data and whose promotion tool authenticates nothing.

**As designed in current source: the gates hold.** Govern v3's
promotion path (keyed, fingerprint-bound, chain-verified,
provenance-bound, byte-bound, re-measured, regression-blocked even with
approval), the lifecycle construct's propose-only production channel,
and the toolchain's no-override dataset isolation were each verified —
the promotion path additionally by ten exercised tests, all passing.

Recommendation, for Andrei's decision only: retire the staged binaries;
if autonomy is ever to run, build it fresh from current source —
preferably as the lifecycle construct — and re-verify the built
artifacts before any start decision, with D4 addressed or explicitly
accepted. This verification started nothing, and nothing in it should
be read as a start instruction.
