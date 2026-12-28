# Cordon-Inf-v2: Open-Vocabulary Reasoning, Cooperative Sub-Models, Sandboxed Executable Thinking & Autonomous CEL

**Date:** 2026-12-27 (UTC)
**Branch:** `inf/cordon-inf-v2-reasoning` (built on `inf/cordon-inf-engine` @ `9c82b05`, frozen v1 baseline preserved untouched)
**Implementation:** 100% pure Cordon (`.cor`) — `inf/inf_core.cor`, `inf/inf_memory.cor`, `inf/inf_ckpt.cor`, `inf/inf_data.cor`, `inf/inf_exec.cor` (sandboxed Executable Thinking), `inf/inf_collab.cor` (cooperative sub-model orchestrator + AKI verifier), `inf/inf_cli.cor`, `tests/inf_proofs.cor` — compiled with self-hosted `build/cordon`.

**Headline (honest):** v2 did **not** crack compositional reasoning. On the fresh sealed open-vocabulary suite, every neural-only mode scored **0/60**, full execution-assisted scored **0/60**, and post-autonomous-CEL full mode scored **1/60**. On the 100K-token benchmark, retrieval stayed **20/20** but every reasoning mode stayed **0/10**. The raw greedy skill outputs that worked in v1 (chat, C++, recipes) **regressed** in v2_core. The autonomous CEL loop improved its own Bucket-1 probe (0/120 -> 29/120) but that gain **did not transfer** to the sealed Bucket-0 suite.

---

## 1. Frozen Checkpoints & Integrity

All four v2 checkpoints are `18,941,172` bytes, `CINF` v1 magic, `chmod 444` read-only, and were SHA-256 hashed into `runs/SHA256SUMS_V2.txt` **before** any sealed evaluation. Hashes were re-verified unchanged after evaluation. Frozen v1 (`runs/cordon_inf_v1_working.cinf`) and `runs/SHA256SUMS.txt` were not modified and still verify OK.

| Checkpoint | Role | Bytes | Mode | SHA-256 |
|---|---|---:|---|---|
| `runs/cordon_inf_v2_core.cinf` | Core generalist (finetune-v2, 2,200 steps from `cordon_inf_47m_books.cinf`) | 18,941,172 | 444 | `c1808380ee0bbec5c12a97c59996b4c6209b1d7abfa1487cd753f85220c3424b` |
| `runs/cordon_inf_v2_binder.cinf` | Binder-Spec (copy / binding / chains) | 18,941,172 | 444 | `ba48e90eaee2f34c7f35717751dd19f9500d172732d25806460fee06ce5263d5` |
| `runs/cordon_inf_v2_exec.cinf` | ExecCode-Spec (`[EXEC]` -> `.cor`, 900 steps) | 18,941,172 | 444 | `5c2a04fe701cb48418005433ab422f8c352458236550bcc3c47f384eef0172e3` |
| `runs/cordon_inf_v2_autocel.cinf` | v2_core + 2 autonomous CEL cycles x 250 steps | 18,941,172 | 444 | `e50c534c04204971c87e77ee41a0c4ef85972be69f65977cbb75417e0a4f133b` |
| `runs/cordon_inf_v1_working.cinf` (baseline, unchanged) | v1 | 18,941,172 | 444 | `b796a08b84a7a066c839ad14ae2433c3c146a0e011e7137f9392c89993f80107` |

Each checkpoint is one 4.73M-parameter model (`V=768, L=6, D=256, H=8, MLP=640, W=128, S_max=UNBOUNDED`); the full v2 system loads four of them (~18.9M parameters, ~75.8 MB on disk).

Training logs: `runs/v2_train_core.log` (ends `FINETUNE_V2_DONE`, peak `VmHWM 501.9 MB`), `runs/v2_train_exec.log` (ends `TRAIN_SPEC_DONE`, `480.5 MB`), `runs/v2_autocel.log` (ends `AUTO_CEL_DONE`, `492.6 MB`). **`runs/v2_train_binder.log` is empty (0 bytes)** — the Binder-Spec training trace was not captured; the checkpoint itself exists, has the right size/magic, and differs from the other three.

Disjoint data buckets (`inf/inf_data.cor`): identifiers/number pairs are hash-bucketed into Bucket 0 = sealed eval only, Bucket 1 = autonomous CEL only, Bucket 2 = base training only. `eval-v2` uses seed `999001`, Bucket 0; `100k-reason-v2` uses seed `777888`, Bucket 0.

---

## 2. Side-by-Side Scoreboard: v1 vs v2

### A. Language Modeling (`datasets/eval/heldout.txt`, 76,236 tokens; Trigram 32w = 4.0888)

| Model | Held-out 32w | Unbroken stream | Stream delta vs v1 |
|---|---:|---:|---:|
| v1 `cordon_inf_v1_working` | 3.9011 | **3.6584** | — |
| **v2_core** | **3.8852** | 3.7154 | +0.0570 (worse) |
| v2_autocel | 4.0235 | 3.8374 | +0.1790 (worse) |

v2_core is marginally better on fresh 32-token windows (-0.0159) but worse on the unbroken carried-state stream (+0.0570). Autonomous CEL further degraded language modelling.

### B. Fresh Sealed Open-Vocabulary Suite (`eval-v2`, 60 Bucket-0 items: 15 copy, 15 chain2, 10 chain3, 10 arith, 10 cmp), exact match, prompt-stripped greedy

| Mode | Total | copy | chain2 | chain3 | arith | cmp |
|---|---:|---:|---:|---:|---:|---:|
| (A) Solo Neural-Only — v2_core | **0/60** | 0/15 | 0/15 | 0/10 | 0/10 | 0/10 |
| (B) Cooperative Neural-Only — v2_core + Binder-Spec + AKI, NO `.cor` execution | **0/60** | 0/15 | 0/15 | 0/10 | 0/10 | 0/10 |
| (C) Full Execution-Assisted — core + Binder + ExecCode-Spec + sandboxed `.cor` + AKI | **0/60** | 0/15 | 0/15 | 0/10 | 0/10 | 0/10 |
| (D1) Post-Autonomous-CEL — v2_autocel Neural-Only | **0/60** | 0/15 | 0/15 | 0/10 | 0/10 | 0/10 |
| (D2) Post-Autonomous-CEL — v2_autocel Full (with specialists + exec) | **1/60** | 0/15 | 0/15 | 0/10 | 1/10 | 0/10 |

`eval-v2` wall time 152.7 s (`OMP_NUM_THREADS=8`), peak `VmHWM 699.6 MB` (four models loaded).

Execution routing observed: on all 40 copy/chain items, mode C returned `binder_unverified` (neither Binder-Spec nor core passed AKI grounding). On all 20 arith/cmp items, mode C returned `core_solo`, i.e. both ExecCode-Spec and the core `[EXEC]` fallback failed to produce AKI-grounded, compilable, runnable `.cor`, so it fell back to the core neural answer. **Sandboxed execution therefore contributed 0 correct answers in mode C.**

### C. 100,000-Token Multi-Fact Retrieval + Unseen Compositional Reasoning (`100k-reason-v2`, Bucket 0)

| Metric | v1 (`100k-reason`) | v2 |
|---|---:|---:|
| Raw facts retrieved by `inf_memory.cor` | 20/20 | **20/20** |
| Complete 2-fact pairs retrieved | 10/10 | **10/10** |
| (A) Solo Neural-Only e2e | 0/10 (chains 0/5, arith 0/5) | **0/10** (0/5, 0/5) |
| (B) Cooperative Neural-Only e2e | — | **0/10** (0/5, 0/5) |
| (C) Full Execution-Assisted e2e | — | **0/10** (0/5, 0/5) |
| (D1) v2_autocel Neural-Only e2e | — | **0/10** (0/5, 0/5) |
| (D2) v2_autocel Full e2e | — | **0/10** (0/5, 0/5) |
| Stream throughput | 964.1 tok/s | 960.8 tok/s |
| Peak `VmHWM` | 119.62 MB | 225.65 MB (four models resident) |

Wall time 116.9 s.

### D. Other v1 benchmarks (not re-run for v2 in this pass)

| Benchmark | v1 |
|---|---:|
| Unseen relational linkage (240) | 14/240 |
| Sealed CEL multi-step (36) | 0/36 |
| 100K stream RAM / speed | 97.41 MB / 937.5 tok/s |
| 100K NIAH ep=1 | 8/8 |

### E. Raw greedy skill sanity (`v2_core`, `rep_pen = 1.0`) — regression vs v1

| Prompt | v1 | v2_core |
|---|---|---|
| `[SKILL:chat] User: Hello! Who are you?` | coherent chat reply | `:relations] Given 21 + 21 = 110, what is 11 + 11? Answer: 111` |
| `[SKILL:cpp]` factorial | working C++ factorial | garbled C++ fragments |
| `[SKILL:cordon]` max | (v1 emitted C++) | garbled C++ fragments |
| `[SKILL:recipes]` | pasta aglio e olio | C++ loop fragments + `END_COR` |

### F. Native verification

- `./build/cordon check` on all `inf/*.cor`: **OK** (175 declarations, 157 fn).
- `./build/cordon check` on `inf/{core,memory,ckpt,data,collab,exec}` + `tests/inf_proofs.cor`: **OK**.
- `tests/inf_proofs.cor`: **5/5 PASS** — RoPE @ 1,000,000 (1.19e-7), step-vs-chunk (5.96e-8), CINF exact resume (0.0) + corruption rejected, episodic bounded at 100K+, and new `proof_exec_sandbox_safety` (4/4 unsafe snippets blocked, 2/2 safe snippets executed: `85`, `delta_p`).
- Compiler: `build/cordon` == `build/cordon-stage3` (sha256 `7fb1eb90...`), and `cordon-stage2` == `cordon-stage3` byte-for-byte. Note: rebuilding `build/cordon_full.cor` with `build/cordon` produced a binary with a different sha256 (`a227fa42...`), and two consecutive builds of `inf_cli` also differed, so the compiler output is not byte-reproducible in this environment; a fresh-rebuild fixpoint was therefore **not** re-proven here.

---

## 3. Autonomous CEL: Before / After

From `runs/v2_autocel.log` (Bucket-1 probes, solo neural, exact):

| Cycle | Pre-probe | Failure lessons collected | Post-probe | Delta |
|---|---:|---:|---:|---:|
| 1 | 0/120 | 162 | 29/120 | +29 |
| 2 | 1/120 | 160 | 26/120 | +25 |

Caveat: each cycle's post-probe re-tests the **same** 120 Bucket-1 scenarios whose failures were harvested (4x upweighted) into that cycle's lessons, so it measures memorisation/correction of seen items, not generalisation. Cycle 2 starts from a fresh Bucket-1 set and scores 1/120, showing the cycle-1 gain did not carry over to new items.

**Sealed Bucket-0 transfer (the honest delta):**

| Sealed suite | Before (v2_core) | After (v2_autocel) | Delta |
|---|---:|---:|---:|
| `eval-v2` neural-only | 0/60 (A) | 0/60 (D1) | **0** |
| `eval-v2` full | 0/60 (C) | 1/60 (D2) | **+1** |
| `100k-reason-v2` neural-only | 0/10 (A) | 0/10 (D1) | **0** |
| `100k-reason-v2` full | 0/10 (C) | 0/10 (D2) | **0** |
| Held-out unbroken stream loss | 3.7154 | 3.8374 | +0.122 (worse) |

The evaluator does not print D2 answers or `used_model`, so the single D2 hit cannot be attributed from the log; since D1 (autocel solo) got 0/10 arith and the exec fallback is that same solo path, it is consistent with one successful sandboxed execution, but that is an inference.

---

## 4. Failure Analysis

1. **Copying still fails on novel identifiers.** Copy outputs share prefixes with the target sometimes (`exp=[woxvir]` -> `woxstox`, `exp=[trinmal]` -> `tronran`) but never reproduce the full novel string; the model learned the identifier *style*, not induction copying.
2. **Chains reproduce the format, not the bindings.** e.g. `mem=[[MEM] stettra_owner = Pormi; platsen_loc = stettra]` -> `STEP: plannun_loc -> sunnu -> Plunnal / ANSWER: stitstat`. Binder-Spec outputs degenerate repeated-syllable traces and returns empty answers on chains.
3. **Arithmetic uses wrong operands.** e.g. `jitrol = 18; peku = 51` (expected 69) -> `STEP: 18 + 71 = 112`; subtractions collapse to `1`.
4. **Execution path never engaged for the core system.** Mode C arith/cmp all fell back to `core_solo`; ExecCode-Spec (trained to loss ~0.2 on Bucket 2) did not emit grounded runnable code on Bucket 0 under the AKI grounding check, or the code failed the allowlist/compile/run.
5. **Skill regression.** v2 training shifted the output distribution toward reasoning/EXEC formats, destroying v1's working chat/C++/recipe outputs — a replay/regression failure relative to the mission requirement to preserve mastered skills.

---

## 5. Raw Unedited Outputs

### `runs/eval_v2.txt`
```text
EVAL_V2_LM core_32w=3.885239079594612 core_stream=3.715415973927888 autocel_32w=4.023529432713985 autocel_stream=3.837445948562283 heldout_tokens=76236
  SEALED[0] kind=copy exp=[barlit] A_solo=[brelgril/0] B_coop=[Pluzox/0:binder_unverified] C_exec=[Pluzox/0:binder_unverified] D1_auto=[breplil/0] mem=[[MEM] woxgal = barlit; ricrun = crolmel] rawA=[ANSWER: brelgril<NL>] rawC=[ANSWER: Pluzox<NL>]
  SEALED[1] kind=copy exp=[trinmal] A_solo=[tronran/0] B_coop=[Plunkun/0:binder_unverified] C_exec=[Plunkun/0:binder_unverified] D1_auto=[tronwan/0] mem=[[MEM] ferdrat = Jugrin; nunbre = trinmal] rawA=[ANSWER: tronran<NL>] rawC=[ANSWER: Plunkun<NL>]
  SEALED[2] kind=copy exp=[Faha] A_solo=[Bixjal/0] B_coop=[Pliltre/0:binder_unverified] C_exec=[Pliltre/0:binder_unverified] D1_auto=[Katjir/0] mem=[[MEM] doda = Faha; junmi = Hujar] rawA=[ANSWER: Bixjal<NL>] rawC=[ANSWER: Pliltre<NL>]
  SEALED[3] kind=copy exp=[woxvir] A_solo=[woxstox/0] B_coop=[Plargral/0:binder_unverified] C_exec=[Plargral/0:binder_unverified] D1_auto=[Garsto/0] mem=[[MEM] gerdrin = woxvir; haxhor = Grustor] rawA=[ANSWER: woxstox<NL>] rawC=[ANSWER: Plargral<NL>]
  SEALED[4] kind=copy exp=[metbar] A_solo=[woxbrix/0] B_coop=[Plunstol/0:binder_unverified] C_exec=[Plunstol/0:binder_unverified] D1_auto=[kelbi/0] mem=[[MEM] trornax = kunax; faxplil = metbar] rawA=[ANSWER: woxbrix<NL>] rawC=[ANSWER: Plunstol<NL>]
  SEALED[5] kind=copy exp=[nollen] A_solo=[jalzun/0] B_coop=[zixzo/0:binder_unverified] C_exec=[zixzo/0:binder_unverified] D1_auto=[jirzir/0] mem=[[MEM] betbrin = nollen; sarhil = jilzix] rawA=[ANSWER: jalzun<NL>] rawC=[ANSWER: zixzo<NL>]
  SEALED[6] kind=copy exp=[gronat] A_solo=[gritkar/0] B_coop=[grertral/0:binder_unverified] C_exec=[grertral/0:binder_unverified] D1_auto=[gaza/0] mem=[[MEM] tritdon = gronat; granbo = Ketkar] rawA=[ANSWER: gritkar<NL>] rawC=[ANSWER: grertral<NL>]
  SEALED[7] kind=copy exp=[daxsta] A_solo=[dirvan/0] B_coop=[Plustol/0:binder_unverified] C_exec=[Plustol/0:binder_unverified] D1_auto=[draxstil/0] mem=[[MEM] plarmol = daxsta; jilstor = Repon] rawA=[ANSWER: dirvan<NL>] rawC=[ANSWER: Plustol<NL>]
  SEALED[8] kind=copy exp=[linpar] A_solo=[Brunstat/0] B_coop=[Platzin/0:binder_unverified] C_exec=[Platzin/0:binder_unverified] D1_auto=[Dranbir/0] mem=[[MEM] falplin = linpar; jezel = Plufit] rawA=[ANSWER: Brunstat<NL>] rawC=[ANSWER: Platzin<NL>]
  SEALED[9] kind=copy exp=[Vatbu] A_solo=[Brerstet/0] B_coop=[Plungrun/0:binder_unverified] C_exec=[Plungrun/0:binder_unverified] D1_auto=[Katvan/0] mem=[[MEM] tanvor = Trunstax; datzin = Vatbu] rawA=[ANSWER: Brerstet<NL>] rawC=[ANSWER: Plungrun<NL>]
  SEALED[10] kind=copy exp=[Geldi] A_solo=[Brixvit/0] B_coop=[Dretkax/0:binder_unverified] C_exec=[Dretkax/0:binder_unverified] D1_auto=[Hitdra/0] mem=[[MEM] virdri = Geldi; nelbrix = Dunsta] rawA=[ANSWER: Brixvit<NL>] rawC=[ANSWER: Dretkax<NL>]
  SEALED[11] kind=copy exp=[jatjan] A_solo=[jaljal/0] B_coop=[Plilgrix/0:binder_unverified] C_exec=[Plilgrix/0:binder_unverified] D1_auto=[jirjir/0] mem=[[MEM] groxrol = jatjan; pirtet = Grotret] rawA=[ANSWER: jaljal<NL>] rawC=[ANSWER: Plilgrix<NL>]
  SEALED[12] kind=copy exp=[zokin] A_solo=[grerror/0] B_coop=[zoxtrun/0:binder_unverified] C_exec=[zoxtrun/0:binder_unverified] D1_auto=[gronjo/0] mem=[[MEM] tragun = zokin; crinlu = grarjal] rawA=[ANSWER: grerror<NL>] rawC=[ANSWER: zoxtrun<NL>]
  SEALED[13] kind=copy exp=[bratmal] A_solo=[bronplil/0] B_coop=[Platstix/0:binder_unverified] C_exec=[Platstix/0:binder_unverified] D1_auto=[brarsan/0] mem=[[MEM] porwel = bratmal; koxfer = rilrox] rawA=[ANSWER: bronplil<NL>] rawC=[ANSWER: Platstix<NL>]
  SEALED[14] kind=copy exp=[storwan] A_solo=[stitstel/0] B_coop=[grolgon/0:binder_unverified] C_exec=[grolgon/0:binder_unverified] D1_auto=[gaxtra/0] mem=[[MEM] siner = girwet; fanbor = storwan] rawA=[ANSWER: stitstel<NL>] rawC=[ANSWER: grolgon<NL>]
  SEALED[15] kind=chain2 exp=[Pormi] A_solo=[stitstat/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[sitstate/0] mem=[[MEM] stettra_owner = Pormi; platsen_loc = stettra] rawA=[STEP: plannun_loc -> sunnu -> Plunnal<NL>ANSWER: stitstat<NL>] rawC=[STEP: platsti_loc -> stitner -> latpla -> rerpla -> latpla -> rertro -> s]
  SEALED[16] kind=chain2 exp=[Faxnal] A_solo=[stitdrix/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[droxtrix/0] mem=[[MEM] trerra_loc = datlun; sincril_loc = densit; densit_owner = Faxnal] rawA=[STEP: stelcril_loc -> drildan -> Plunbri<NL>ANSWER: stitdrix<NL>] rawC=[STEP: stelcril_loc -> trelpla -> crercrix -> stiltrpla -> stixcro -> sti]
  SEALED[17] kind=chain2 exp=[Garzar] A_solo=[plorzal/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[plonzun/0] mem=[[MEM] troxtrin_loc = batril; roxzol_loc = plungon; plungon_owner = Garzar] rawA=[STEP: folza_loc -> planwal -> Plunzan<NL>ANSWER: plorzal<NL>] rawC=[STEP: lixzol_loc -> plonzol -> plonzol -> runplun -> jolla -> zunplun ]
  SEALED[18] kind=chain2 exp=[Crilet] A_solo=[plitplor/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[sixtri/0] mem=[[MEM] plorbax_loc = saxfet; saxfet_owner = Crilet] rawA=[STEP: planax_loc -> stitde -> Plunra<NL>ANSWER: plitplor<NL>] rawC=[STEP: plortix_loc -> treltrix -> trelfan -> trixtril -> plontril -> t]
  SEALED[19] kind=chain2 exp=[Siwit] A_solo=[drunzal/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[dronzir/0] mem=[[MEM] fetnon_loc = nongal; milzan_loc = dretren; dretren_owner = Siwit] rawA=[STEP: wunzun_loc -> drunnal -> Plunzan<NL>ANSWER: drunzal<NL>] rawC=[STEP: molzu_loc -> tretbro -> trunbrun -> runtrun -> zolbrun -> brun]
  SEALED[20] kind=chain2 exp=[Trardren] A_solo=[gontrin/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[ronran/0] mem=[[MEM] grerver_loc = dixlix; dixlix_owner = Trardren] rawA=[STEP: grunle_loc -> grerrin -> Paxrin<NL>ANSWER: gontrin<NL>] rawC=[STEP: gratne_loc -> rergro -> grergro -> gilgrer -> rergro -> grergror -]
  SEALED[21] kind=chain2 exp=[Cretin] A_solo=[katcrar/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[larxrar/0] mem=[[MEM] stongrar_loc = kolgrit; largax_loc = sucron; sucron_owner = Cretin] rawA=[STEP: lalgrit_loc -> kancral -> Strarbron<NL>ANSWER: katcrar<NL>] rawC=[STEP: latgrox_loc -> crergro -> crergro -> crergro -> grergro -> grer]
  SEALED[22] kind=chain2 exp=[Sundat] A_solo=[trontral/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[tronwun/0] mem=[[MEM] trerlir_owner = Sundat; volsen_loc = trerlir] rawA=[STEP: vaxsol_loc -> trarstix -> Trunhix<NL>ANSWER: trontral<NL>] rawC=[STEP: vunhun_loc -> trunhun -> fungrun -> truntrun -> rungrun -> grun]
  SEALED[23] kind=chain2 exp=[Wante] A_solo=[jetjal/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[grerjir/0] mem=[[MEM] balwe_loc = gronjon; gronjon_owner = Wante] rawA=[STEP: brunlet_loc -> grinjan -> Plunjun<NL>ANSWER: jetjal<NL>] rawC=[STEP: bonbon_loc -> grerbo -> STEP: brerbro -> brerbro -> rerbro -> b]
  SEALED[24] kind=chain2 exp=[Galbil] A_solo=[dratbron/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[keltran/0] mem=[[MEM] wolbi_loc = grenner; kinu_loc = drernon; drernon_owner = Galbil] rawA=[STEP: kanhe_loc -> dratrin -> Planbron<NL>ANSWER: dratbron<NL>] rawC=[STEP: kerin_loc -> brerro -> Drerku -> rerbro -> rerbro -> rerbrer -> ]
  SEALED[25] kind=chain2 exp=[Witgi] A_solo=[grircre -> plonwun -> plu/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[plir/0] mem=[[MEM] plirbor_loc = groxwol; groxwol_owner = Witgi] rawA=[STEP: plircro_loc -> grerrin -> Storri<NL>ANSWER: grircre -> plonwun -> plu] rawC=[STEP: plirbri_loc -> rerbrix -> brerbro -> brixbro -> plonbro -> plan]
  SEALED[26] kind=chain2 exp=[Plagren] A_solo=[mattun/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[ERron/0] mem=[[MEM] wixplix_loc = tirmer; wixplin_loc = diplel; diplel_owner = Plagren] rawA=[STEP: maxplor_loc -> folplon -> Statplun<NL>ANSWER: mattun<NL>] rawC=[STEP: -> plarrix -> Drerker -> lerplix -> rerpla -> larpla -> rerpla ]
  SEALED[27] kind=chain2 exp=[Jeldu] A_solo=[stilbril/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[stilbril/0] mem=[[MEM] stelkel_loc = plilbal; plilbal_owner = Jeldu] rawA=[STEP: stelkir_loc -> plila -> Plunbri<NL>ANSWER: stilbril<NL>] rawC=[STEP: stilku_loc -> plubril -> plonpla -> stillbril -> stilpla -> stil]
  SEALED[28] kind=chain2 exp=[Sudro] A_solo=[trontrox/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[trontran/0] mem=[[MEM] troxgat_loc = trersol; trersol_owner = Sudro] rawA=[STEP: troxgro_loc -> tronstix -> Trunlet<NL>ANSWER: trontrox<NL>] rawC=[STEP: troxgir_loc -> dritgrix -> drixgrix -> trixdrix -> drixgrix ->]
  SEALED[29] kind=chain2 exp=[Girmir] A_solo=[firbret/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[ERbir/0] mem=[[MEM] tebri_owner = Girmir; beton_loc = tebri] rawA=[STEP: letter_loc -> firbri -> Tretbor<NL>ANSWER: firbret<NL>] rawC=[STEP: fonSTEP: fatton_loc -> Donri -> fonson -> tretgril -> fertri -> g]
  SEALED[30] kind=chain3 exp=[Dilter] A_solo=[gritbril/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[planbir/0] mem=[[MEM] gumet = pengrol; rubor = gumet; pengrol = Dilter] rawA=[STEP: firbun -> plonwal -> plitpli -> plilt<NL>ANSWER: gritbril<NL>] rawC=[STEP: ferbon -> gritbri -> dritbri -> brergril -> brerdro -> brerbro -]
  SEALED[31] kind=chain3 exp=[Molbi] A_solo=[crixvu/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[crixbir/0] mem=[[MEM] rixza = wersox; crilmor = Molbi; wersox = crilmor] rawA=[STEP: rixvu -> crixcri -> crixbri -> crixku<NL>ANSWER: crixvu<NL>] rawC=[STEP: lixval -> crixfan -> TEP: foxvax -> crixfox -> zoxvox -> vo]
  SEALED[32] kind=chain3 exp=[Wetset] A_solo=[dro/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[dingril/0] mem=[[MEM] trohal = bolgir; dretgri = Wetset; bolgir = dretgri] rawA=[STEP: trolwal -> datgril -> driggril -> drolgril -> trolgril<NL>ANSWER: dro] rawC=[STEP: trilrol -> dritgri -> grilgril -> tritgri -> trilgril -> gritd]
  SEALED[33] kind=chain3 exp=[Tatdrat] A_solo=[/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[grerrun/0] mem=[[MEM] zilnor = gratzol; gratzol = worsi; worsi = Tatdrat] rawA=[STEP: zunnal -> grerzun -> grerrin -> grernal -> grerrin -> Starstol<NL>ANSWER: ] rawC=[STEP: zolkin -> drerzin -> kolker -> zirzol -> trunbrun -> drunzol -> zol]
  SEALED[34] kind=chain3 exp=[Bronven] A_solo=[/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[plarzun/0] mem=[[MEM] pitfit = vaxtir; vaxtir = Bronven; trarzer = pitfit] rawA=[STEP: tratvin -> planwal -> planzun -> planzun -> tranzix -> planzax<NL>] rawC=[STEP: trerzin -> plarzor -> pludror -> zudro -> latpla -> planjor -> pl]
  SEALED[35] kind=chain3 exp=[Molpin] A_solo=[planstox/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[-> ploxstel -> koxplunzo/0] mem=[[MEM] stolvor = koxre; ploxrin = Molpin; koxre = ploxrin] rawA=[STEP: foxvox -> koxplon -> Streza<NL>ANSWER: planstox<NL>] rawC=[STEP: volvol -> plenzol -> plunstol -> zolplun -> vunplun -> runjol ->]
  SEALED[36] kind=chain3 exp=[Roxvu] A_solo=[stilplu/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[sixstax/0] mem=[[MEM] starnol = soxtrit; trinsta = starnol; soxtrit = Roxvu] rawA=[STEP: tratste -> stilplu -> Trarstun -> trarsten -> trarstel<NL>ANSWER: stilplu] rawC=[STEP: trerzet -> trerzin -> trerwor -> varzor -> vartro -> trertror -> trer]
  SEALED[37] kind=chain3 exp=[Zanpi] A_solo=[firfol/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[pixmun/0] mem=[[MEM] sunbin = Zanpi; fatvin = sunbin; crunfet = fatvin] rawA=[STEP: crunstat -> sun -> sun -> Zinten<NL>ANSWER: firfol<NL>] rawC=[STEP: cruncrun -> vunfun -> runcrun -> runjun -> truncrun -> zunrun -]
  SEALED[38] kind=chain3 exp=[Cronkin] A_solo=[crixrix/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[plixra/0] mem=[[MEM] plixstel = Cronkin; crixfan = plixstel; zoxdat = crixfan] rawA=[STEP: zoxdri -> crixkar -> crixdrix<NL>ANSWER: crixrix<NL>] rawC=[STEP: zoxdri -> plixgri -> trirzox -> crergrix -> trixvel -> voxc]
  SEALED[39] kind=chain3 exp=[Lorzi] A_solo=[bronbron/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[brelbir/0] mem=[[MEM] ramil = Lorzi; bretbra = ramil; fanpel = bretbra] rawA=[STEP: firlu -> bronbron -> Trerbrun<NL>ANSWER: bronbron<NL>] rawC=[STEP: fonla -> brilzi -> Pluzin -> trirki -> lonlo -> zibrit -> lon]
  SEALED[40] kind=arith exp=[69] A_solo=[112/0] B_coop=[112/0:core_neural_arith] C_exec=[112/0:core_solo] D1_auto=[91/0] mem=[[MEM] jitrol = 18; peku = 51] rawA=[STEP: 18 + 71 = 112<NL>ANSWER: 112<NL>] rawC=[STEP: 18 + 71 = 112<NL>ANSWER: 112<NL>]
  SEALED[41] kind=arith exp=[31] A_solo=[1/0] B_coop=[1/0:core_neural_arith] C_exec=[1/0:core_solo] D1_auto=[39/0] mem=[[MEM] dritwir = 18; mitpin = 49] rawA=[STEP: 18 - 18 = 1<NL>ANSWER: 1<NL>] rawC=[STEP: 18 - 18 = 1<NL>ANSWER: 1<NL>]
  SEALED[42] kind=arith exp=[105] A_solo=[127/0] B_coop=[127/0:core_neural_arith] C_exec=[127/0:core_solo] D1_auto=[123/0] mem=[[MEM] trermar = 75; gattrox = 30] rawA=[STEP: 75 + 22 = 127<NL>ANSWER: 127<NL>] rawC=[STEP: 75 + 22 = 127<NL>ANSWER: 127<NL>]
  SEALED[43] kind=arith exp=[21] A_solo=[1/0] B_coop=[1/0:core_neural_arith] C_exec=[1/0:core_solo] D1_auto=[13/0] mem=[[MEM] pina = 68; relbax = 89] rawA=[STEP: 88 - 78 = 1<NL>ANSWER: 1<NL>] rawC=[STEP: 88 - 78 = 1<NL>ANSWER: 1<NL>]
  SEALED[44] kind=arith exp=[67] A_solo=[78/0] B_coop=[78/0:core_neural_arith] C_exec=[78/0:core_solo] D1_auto=[49/0] mem=[[MEM] ganbrix = 49; ditbre = 18] rawA=[STEP: 17 + 11 = 79<NL>ANSWER: 78<NL>] rawC=[STEP: 17 + 11 = 79<NL>ANSWER: 78<NL>]
  SEALED[45] kind=arith exp=[27] A_solo=[11/0] B_coop=[11/0:core_neural_arith] C_exec=[11/0:core_solo] D1_auto=[39/0] mem=[[MEM] pitdral = 42; starcrir = 69] rawA=[STEP: 68 - 41 = 11<NL>ANSWER: 11<NL>] rawC=[STEP: 68 - 41 = 11<NL>ANSWER: 11<NL>]
  SEALED[46] kind=arith exp=[43] A_solo=[75/0] B_coop=[75/0:core_neural_arith] C_exec=[75/0:core_solo] D1_auto=[37/0] mem=[[MEM] zolzox = 17; kalgran = 26] rawA=[STEP: 15 + 15 = 76<NL>ANSWER: 75<NL>] rawC=[STEP: 15 + 15 = 76<NL>ANSWER: 75<NL>]
  SEALED[47] kind=arith exp=[23] A_solo=[20/0] B_coop=[20/0:core_neural_arith] C_exec=[20/0:core_solo] D1_auto=[33/0] mem=[[MEM] tratbet = 87; plinrel = 64] rawA=[STEP: 70 - 53 = 20<NL>ANSWER: 20<NL>] rawC=[STEP: 70 - 53 = 20<NL>ANSWER: 20<NL>]
  SEALED[48] kind=arith exp=[148] A_solo=[122/0] B_coop=[122/0:core_neural_arith] C_exec=[122/0:core_solo] D1_auto=[127/0] mem=[[MEM] zinbrin = 92; konlil = 56] rawA=[STEP: 80 + 70 = 122<NL>ANSWER: 122<NL>] rawC=[STEP: 80 + 70 = 122<NL>ANSWER: 122<NL>]
  SEALED[49] kind=arith exp=[64] A_solo=[1/0] B_coop=[1/0:core_neural_arith] C_exec=[1/0:core_solo] D1_auto=[69/0] mem=[[MEM] kirbun = 81; drinrun = 17] rawA=[STEP: 11 - 17 = 1<NL>ANSWER: 1<NL>] rawC=[STEP: 11 - 17 = 1<NL>ANSWER: 1<NL>]
  SEALED[50] kind=cmp exp=[jenwat] A_solo=[sunwun/0] B_coop=[sunwun/0:core_neural_arith] C_exec=[sunwun/0:core_solo] D1_auto=[sizun/0] mem=[[MEM] jenwat = 60; sirhin = 35] rawA=[STEP: 54 vs 26 -> 54<NL>ANSWER: sunwun<NL>] rawC=[STEP: 54 vs 26 -> 54<NL>ANSWER: sunwun<NL>]
  SEALED[51] kind=cmp exp=[brixkan] A_solo=[watrix/0] B_coop=[watrix/0:core_neural_arith] C_exec=[watrix/0:core_solo] D1_auto=[mitkir/0] mem=[[MEM] brixkan = 88; wenne = 61] rawA=[STEP: 78 vs 81 -> 8<NL>ANSWER: watrix<NL>] rawC=[STEP: 78 vs 81 -> 8<NL>ANSWER: watrix<NL>]
  SEALED[52] kind=cmp exp=[kirfin] A_solo=[workar/0] B_coop=[workar/0:core_neural_arith] C_exec=[workar/0:core_solo] D1_auto=[matwan/0] mem=[[MEM] kirfin = 22; wiror = 19] rawA=[STEP: 15 vs 29 -> 8<NL>ANSWER: workar<NL>] rawC=[STEP: 15 vs 29 -> 8<NL>ANSWER: workar<NL>]
  SEALED[53] kind=cmp exp=[wepox] A_solo=[wunkir/0] B_coop=[wunkir/0:core_neural_arith] C_exec=[wunkir/0:core_solo] D1_auto=[mil/0] mem=[[MEM] gankil = 28; wepox = 46] rawA=[STEP: 25 vs 27 -> 46<NL>ANSWER: wunkir<NL>] rawC=[STEP: 25 vs 27 -> 46<NL>ANSWER: wunkir<NL>]
  SEALED[54] kind=cmp exp=[brilbel] A_solo=[bronril/0] B_coop=[bronril/0:core_neural_arith] C_exec=[bronril/0:core_solo] D1_auto=[droltril/0] mem=[[MEM] trodron = 19; brilbel = 92] rawA=[STEP: 14 vs 18 -> 83<NL>ANSWER: bronril<NL>] rawC=[STEP: 14 vs 18 -> 83<NL>ANSWER: bronril<NL>]
  SEALED[55] kind=cmp exp=[dretbrax] A_solo=[dret/0] B_coop=[dret/0:core_neural_arith] C_exec=[dret/0:core_solo] D1_auto=[dretdro/0] mem=[[MEM] dofor = 26; dretbrax = 63] rawA=[STEP: 24 vs 24 -> 61<NL>ANSWER: dret<NL>] rawC=[STEP: 24 vs 24 -> 61<NL>ANSWER: dret<NL>]
  SEALED[56] kind=cmp exp=[hirnor] A_solo=[rerwun/0] B_coop=[rerwun/0:core_neural_arith] C_exec=[rerwun/0:core_solo] D1_auto=[rondra/0] mem=[[MEM] hirnor = 54; ratdan = 52] rawA=[STEP: 74 vs 54 -> 54<NL>ANSWER: rerwun<NL>] rawC=[STEP: 74 vs 54 -> 54<NL>ANSWER: rerwun<NL>]
  SEALED[57] kind=cmp exp=[lanjor] A_solo=[maxjal/0] B_coop=[maxjal/0:core_neural_arith] C_exec=[maxjal/0:core_solo] D1_auto=[matjir/0] mem=[[MEM] lanjor = 53; malrax = 41] rawA=[STEP: 41 vs 51 -> 51<NL>ANSWER: maxjal<NL>] rawC=[STEP: 41 vs 51 -> 51<NL>ANSWER: maxjal<NL>]
  SEALED[58] kind=cmp exp=[torplir] A_solo=[tronplir/0] B_coop=[tronplir/0:core_neural_arith] C_exec=[tronplir/0:core_solo] D1_auto=[trontrir/0] mem=[[MEM] renger = 18; torplir = 39] rawA=[STEP: 18 vs 11 -> 4<NL>ANSWER: tronplir<NL>] rawC=[STEP: 18 vs 11 -> 4<NL>ANSWER: tronplir<NL>]
  SEALED[59] kind=cmp exp=[kilrir] A_solo=[brelku/0] B_coop=[brelku/0:core_neural_arith] C_exec=[brelku/0:core_solo] D1_auto=[brirjir/0] mem=[[MEM] brazor = 34; kilrir = 43] rawA=[STEP: 32 vs 34 -> 40<NL>ANSWER: brelku<NL>] rawC=[STEP: 32 vs 34 -> 40<NL>ANSWER: brelku<NL>]
EVAL_V2_MODE_A_SOLO_NEURAL total=0/60 copy=0/15 chain2=0/15 chain3=0/10 arith=0/10 cmp=0/10
EVAL_V2_MODE_B_COOP_NEURAL total=0/60 copy=0/15 chain2=0/15 chain3=0/10 arith=0/10 cmp=0/10
EVAL_V2_MODE_C_EXEC_ASSIST total=0/60 copy=0/15 chain2=0/15 chain3=0/10 arith=0/10 cmp=0/10
EVAL_V2_MODE_D1_AUTOCEL_SOLO total=0/60 copy=0/15 chain2=0/15 chain3=0/10 arith=0/10 cmp=0/10
EVAL_V2_MODE_D2_AUTOCEL_FULL total=1/60 copy=0/15 chain2=0/15 chain3=0/10 arith=1/10 cmp=0/10
SKILL_CHECK[0] raw=[:relations] Given 21 + 21 = 110, what is 11 + 11? Answer: 111<NL><NL>]
SKILL_CHECK[1] raw=[int fif(return al is_val(int n) {<NL>    int res = 10, int b) {<NL>    if (n <= 1;<NL>    return x;<NL>}<NL><NL>]
SKILL_CHECK[2] raw=[int clamp_val(int x, int lo, int b) {<NL>    int i = 1;<NL>    for (int i = 2; i <= i <= n; ++i) {<NL>        ]
SKILL_CHECK[3] raw=[int add(int a, int b) {<NL>    int i = 2; i <= n; ++i) {<NL>        int clamp_COR<NL>END_COR<NL>END_COR<NL>END_]
EVAL_V2_DONE VmHWM_MB=699.6484375
```

### `runs/reason_100k_v2.txt`
```text
REASON_100K_V2_START depth=100000 p10=10000 p60=60000 items=10 bucket=0_sealed
REASON_100K_V2_STREAMED tokens=100000 tok_per_s=960.808616531673 ep_count=25 VmHWM_MB=225.6484375
  ITEM[0] kind=chain mem=[[MEM] terstal_loc = braxpet; braxpet_owner = Bundi] exp=[Bundi] A_solo=[bretstin/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[brestel/0] rawA=[STEP: critstat_loc -> bretsten -> Plitsten<NL>ANSWER: bretstin<NL>] rawC=[STEP: fon_loc -> bonku -> Dunbun -> fonbun -> funbun -> funbun -> bun]
  ITEM[1] kind=chain mem=[[MEM] solcror_loc = brilsu; brilsu_owner = Plarme] exp=[Plarme] A_solo=[stitplu/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[stitrit/0] rawA=[STEP: stecrat_loc -> britpli -> Trunlel<NL>ANSWER: stitplu<NL>] rawC=[STEP: stirtrun_loc -> cruntrun -> lruntrun -> runtrun -> stirlrun -> ]
  ITEM[2] kind=chain mem=[[MEM] crinpit_loc = sitser; sitser_owner = Hoxhil] exp=[Hoxhil] A_solo=[crunnal/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[stoxpen/0] rawA=[STEP: crunplo_loc -> sunnu -> Poplan<NL>ANSWER: crunnal<NL>] rawC=[STEP: crerpir_loc -> rercro -> crercro -> gilcro -> rercro -> rercro -]
  ITEM[3] kind=chain mem=[[MEM] tratkon_loc = setmix; setmix_owner = Britpet] exp=[Britpet] A_solo=[natku/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[stotkix/0] rawA=[STEP: tratkor_loc -> stitman -> Plunkir<NL>ANSWER: natku<NL>] rawC=[STEP: tratner_loc -> trermer -> rerju -> trerwor -> trerwor -> rerfan -> ]
  ITEM[4] kind=chain mem=[[MEM] drilmin_loc = semir; semir_owner = Rinplon] exp=[Rinplon] A_solo=[natplor/0] B_coop=[/0:binder_unverified] C_exec=[/0:binder_unverified] D1_auto=[dinplun/0] rawA=[STEP: drilmol_loc -> stilplu -> Trel<NL>ANSWER: natplor<NL>] rawC=[STEP: drolfit_loc -> stitgril -> drilgri -> largril -> trilgril -> stil]
  ITEM[5] kind=arith mem=[[MEM] filji = 19; nethox = 68] exp=[87] A_solo=[110/0] B_coop=[110/0:core_neural_arith] C_exec=[110/0:core_solo] D1_auto=[99/0] rawA=[STEP: 18 + 79 = 110<NL>ANSWER: 110<NL>] rawC=[STEP: 18 + 79 = 110<NL>ANSWER: 110<NL>]
  ITEM[6] kind=arith mem=[[MEM] cratgrax = 77; golar = 66] exp=[11] A_solo=[1/0] B_coop=[1/0:core_neural_arith] C_exec=[1/0:core_solo] D1_auto=[22/0] rawA=[STEP: 77 - 56 = 1<NL>ANSWER: 1<NL>] rawC=[STEP: 77 - 56 = 1<NL>ANSWER: 1<NL>]
  ITEM[7] kind=arith mem=[[MEM] diga = 33; rintit = 61] exp=[94] A_solo=[111/0] B_coop=[111/0:core_neural_arith] C_exec=[111/0:core_solo] D1_auto=[31/0] rawA=[STEP: 21 + 41 = 111<NL>ANSWER: 111<NL>] rawC=[STEP: 21 + 41 = 111<NL>ANSWER: 111<NL>]
  ITEM[8] kind=arith mem=[[MEM] pelkax = 48; larplol = 76] exp=[larplol] A_solo=[plankir/0] B_coop=[plankir/0:core_neural_arith] C_exec=[plankir/0:core_solo] D1_auto=[lendel/0] rawA=[STEP: 75 vs 47 -> 76<NL>ANSWER: plankir<NL>] rawC=[STEP: 75 vs 47 -> 76<NL>ANSWER: plankir<NL>]
  ITEM[9] kind=arith mem=[[MEM] plentrir = 92; droxsit = 51] exp=[41] A_solo=[11/0] B_coop=[11/0:core_neural_arith] C_exec=[11/0:core_solo] D1_auto=[22/0] rawA=[STEP: 71 - 51 = 11<NL>ANSWER: 11<NL>] rawC=[STEP: 71 - 51 = 11<NL>ANSWER: 11<NL>]
REASON_100K_V2_RETRIEVAL facts=20/20 pairs=10/10
REASON_100K_V2_MODE_A_SOLO_NEURAL e2e=0/10 chains=0/5 arith=0/5
REASON_100K_V2_MODE_B_COOP_NEURAL e2e=0/10 chains=0/5 arith=0/5
REASON_100K_V2_MODE_C_EXEC_ASSIST e2e=0/10 chains=0/5 arith=0/5
REASON_100K_V2_MODE_D1_AUTOCEL_SOLO e2e=0/10 chains=0/5 arith=0/5
REASON_100K_V2_MODE_D2_AUTOCEL_FULL e2e=0/10 chains=0/5 arith=0/5 VmHWM_MB=225.6484375
```

### `runs/v2_autocel.log`
```text
AUTO_CEL_CYCLE[1] pre_probe=0/120 collected_failure_lessons=162
AUTO_CEL_CYCLE[1] post_probe=29/120 delta=29
AUTO_CEL_CYCLE[2] pre_probe=1/120 collected_failure_lessons=160
AUTO_CEL_CYCLE[2] post_probe=26/120 delta=25
```

---

## 6. Reproduction

```bash
./build/cordon check inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_collab.cor inf/inf_exec.cor inf/inf_cli.cor
./build/cordon check inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_collab.cor inf/inf_exec.cor tests/inf_proofs.cor
./build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_collab.cor inf/inf_exec.cor inf/inf_cli.cor -o /tmp/inf_cli
./build/cordon build inf/inf_core.cor inf/inf_memory.cor inf/inf_ckpt.cor inf/inf_data.cor inf/inf_collab.cor inf/inf_exec.cor tests/inf_proofs.cor -o /tmp/inf_proofs
OMP_NUM_THREADS=4 /tmp/inf_proofs

sha256sum -c runs/SHA256SUMS_V2.txt
OMP_NUM_THREADS=8 /tmp/inf_cli eval-v2
OMP_NUM_THREADS=8 /tmp/inf_cli 100k-reason-v2 --tokens 100000
```
