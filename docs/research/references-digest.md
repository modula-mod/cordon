# References Digest — CORDON-ESSENCE-20T Research Programme

> **Status of this document:** These are *external* research references, studied for design ideas only.
> No weights, code, datasets, or frameworks from any of these works have been imported into Cordon,
> and none may be. Every mechanism described below would have to be re-implemented natively in Cordon
> and proven under Cordon's own evidence gates before it counts as a Cordon capability.
> All quantitative figures are the claims of the cited papers/summaries, not Cordon measurements.
> Compiled 2026-12-26 from the papers' abstracts and freely accessible summaries.

The four references map onto the four levers of the ESSENCE-20T objective — representing far more
*logical* capability than the *physically stored* parameters:

1. **Generative parameter compression** — HyperNetworks (weights are *generated*, not stored).
2. **Sparse experts** — DeepSeek-V3 / DeepSeekMoE (most parameters are *inactive* per token).
3. **Offloaded / streamed computation** — FlexGen (weights live in a memory hierarchy, not in RAM).
4. **Retrieval** — RETRO (knowledge lives in an external database, not in parameters at all).

---

## 1. HyperNetworks — Ha, Dai & Le (2016)

Source: https://arxiv.org/abs/1609.09106

### Core mechanism

A hypernetwork is a small network whose job is to *generate the weights* of a second, larger
"main" network, in place of storing those weights as independent learned parameters. The paper
draws a genotype/phenotype analogy: the hypernetwork plus a set of small learned embedding
vectors is the compact genotype; the main network's weight matrices are the expressed phenotype.
In the **static** form (for convolutional networks), each layer of the main network is described
by a low-dimensional learned embedding, and a small shared generator network maps that embedding
to the layer's full kernel — a relaxed form of weight sharing across layers, since all layers'
weights are produced by one shared function. In the **dynamic** form (HyperLSTM, for recurrent
networks), the hypernetwork is itself a small RNN that reads the input and the main LSTM's
previous hidden state at every timestep and emits an embedding from which the main network's
weights for that timestep are produced, so the main network's weights change as the sequence
unfolds. Both forms are trained end-to-end with ordinary backpropagation. To keep the dynamic
form affordable, the implementation used in the paper does not regenerate whole matrices from
scratch; it produces per-row scaling vectors applied to a base weight matrix (the full
generate-a-linear-combination-of-N_z-matrices variant costs roughly N_z× the memory).

### Key quantitative results claimed

- **CIFAR-10 (static):** a hypernetwork version of Wide ResNet 40-2 reached **7.23% test error
  with 0.148M learnable parameters**, versus the directly trained WRN 40-2 at **5.66% error with
  2.236M parameters** — i.e. roughly **15× fewer learned parameters** in exchange for ~1.6 points
  of error. The smaller WRN 40-1 comparison: 8.02% error / 0.097M (hyper) vs 6.73% / 0.563M (direct).
- **MNIST (static, illustrative):** a 12,544-weight convolutional kernel generated from a
  4-number embedding by a hypernetwork of ~4,240 parameters, at 99.24% test accuracy vs 99.28%
  for the directly learned kernel — near-zero quality cost at toy scale.
- **Character-level Penn Treebank (dynamic):** Layer Norm HyperLSTM (1000 units) reached
  **1.250 bits/character**, vs 1.267 for a Layer Norm LSTM and 1.312 for a plain LSTM; a 2-layer
  Layer Norm HyperLSTM reached **1.219 BPC**.
- **enwik8 (dynamic):** Layer Norm HyperLSTM (2048 units) reached **1.340 BPC**, near the
  state of the art at the time, vs 1.402 for the Layer Norm LSTM baseline.
- **Neural machine translation:** inserting HyperLSTM cells into the production GNMT system
  raised WMT'14 English→French BLEU from 38.95 (baseline LSTM) to **40.03**, a state-of-the-art
  single-model score at the time.
- Caveat noted by reviewers of the paper: the HyperLSTM configurations generally carry *more*
  total parameters than the same-width LSTM baselines (e.g. 4.91M vs 4.26M on Penn Treebank) —
  the dynamic form buys adaptivity, not storage savings; the storage win is specific to the
  static form.

### Design lessons for a small native (CPU-first, self-hosted) implementation

- **Count two different numbers, always.** The static form's lesson is that "parameters" splits
  into *independently learned* parameters (embeddings + generator — the bytes you must store and
  the thing you actually train) and *logical/generated* parameters (the expressed weight
  matrices). Any Cordon generative-compression work must report both, separately — this is
  exactly the parametric metric split the ESSENCE-20T programme requires.
- **Start with scaling-vector generation, not full-matrix generation.** The paper's own
  affordable variant — generate a small vector that scales rows of a shared base matrix — is
  O(rows) generated values per block instead of O(rows × cols), is a handful of tensor ops, and
  fits a small native runtime. Full-matrix generation can come later if the evidence justifies it.
- **Expect a quality tax and measure it honestly.** ~15× fewer learned parameters cost ~1.6
  error points on CIFAR-10. A generated-weights block in Cordon must be essence-proved against
  the dense block it replaces, at matched training budget, before it is used anywhere real.

---

## 2. Sparse Mixture-of-Experts — DeepSeek-V3 Technical Report (DeepSeek-AI, 2024)

Source: https://arxiv.org/abs/2412.19437
(Note: the ESSENCE-20T brief cites this arXiv ID as "the sparse MoE paper"; it is the
DeepSeek-V3 technical report, whose MoE architecture — DeepSeekMoE — is the relevant content.)

### Core mechanism

DeepSeek-V3 is a Mixture-of-Experts transformer in which each token is processed by only a
small, routed subset of the feed-forward parameters, decoupling *total* parameters from
*per-token* compute. Its MoE layers use **fine-grained experts**: instead of a few large
experts, each MoE layer has **1 always-on shared expert plus 256 small routed experts, of
which the router activates 8 per token** (in 58 of the 61 layers). Load balancing is achieved
**without an auxiliary loss**: a per-expert bias term is added to the routing affinity scores
*for the top-k selection only* (the gating weights themselves come from the un-biased scores),
and after each step the bias is nudged up for under-used experts and down for over-used ones —
so balancing never distorts the language-modelling gradient. Two further mechanisms matter for
the footprint story: **Multi-head Latent Attention (MLA)** compresses the key/value cache by
caching a single low-rank latent vector per token per layer (plus a small decoupled RoPE key)
instead of every head's keys and values; and a **multi-token prediction** objective trains the
model to predict more than the next token, densifying the training signal. Training used FP8
mixed precision.

### Key quantitative results claimed

- **671B total parameters, 37B activated per token** (~5.5% active) — the headline
  total-vs-active split.
- **KV cache:** MLA caches ~**576 numbers per token per layer** versus ~32,768 for the model's
  standard multi-head attention layout — summaries of the report put the KV-cache reduction at
  roughly **5–8× versus grouped-query attention** baselines.
- **Training cost:** pre-training on **14.8 trillion tokens** took **2.788M H800 GPU-hours**
  (≈ US$5.576M at $2/GPU-hour, for the official run, excluding prior research/ablations), with
  no irrecoverable loss spikes or rollbacks reported.
- **Quality:** base model MMLU **87.1** (vs 84.4 for the dense LLaMA-3.1 405B base, which
  activates ~11× more parameters per token); chat model MMLU 88.5, MATH-500 90.2, AIME 2024
  39.2 — performance the report presents as comparable to leading closed models of the time
  (GPT-4o, Claude 3.5 Sonnet) and ahead of other open models.
- **Combinatorial routing space:** top-8-of-256 gives over a billion possible expert
  combinations per token per layer — the report's argument for why fine-grained experts
  specialise better than a few large ones.

### Design lessons for a small native (CPU-first, self-hosted) implementation

- **Bias-only load balancing is nearly free to implement.** Cordon's current MoE uses a Switch
  auxiliary loss (coefficient 0.01 in the loss). The DeepSeek approach — a per-expert bias used
  only for selection, updated by a fixed ±γ step from observed load, never entering the loss —
  is a few lines of plain code in the router and removes a gradient-distorting term. It is the
  single cheapest idea in this digest to test natively, with utilisation histograms as evidence.
- **Fine-grained beats coarse at fixed active compute.** Many small experts with a larger k
  (8-of-256) outperformed few large experts (the classic 1–2-of-8) at the same activated size.
  At Cordon's scale the analogue is: prefer more, smaller expert blocks over few big ones, and
  keep one shared always-on expert for common structure so routed experts can specialise.
- **Attack the KV cache as a first-class footprint, not an afterthought.** MLA shows the cache,
  not the weights, can dominate at long context — it is why the ESSENCE-20T physical metric
  must include KV cache and runtime alongside stored bytes. A low-rank latent cache (cache a
  compressed vector, reconstruct keys/values on the fly) is implementable with existing tensor
  ops and is independent of MoE.

---

## 3. FlexGen — Sheng et al. (ICML 2023)

Source: https://proceedings.mlr.press/v202/sheng23a.html

### Core mechanism

FlexGen is an inference engine for running a model far larger than the fast memory available,
by treating GPU memory, CPU memory, and disk as one aggregated memory hierarchy and
*streaming* tensors through it. For a given hardware budget it solves a **linear-programming
optimisation** offline to choose the execution schedule: what fraction of weights, activations,
and KV cache lives on each tier, in what order blocks of the model are loaded, and how large a
batch to run. It processes generation in large blocks (many sequences at once), re-loading each
layer's weights once per block so the I/O cost of streaming is amortised across the whole
batch — trading latency for throughput, aimed at latency-insensitive batched work. On top of
offloading, it **compresses both weights and the attention (KV) cache to 4 bits** with group-wise
quantisation, which the paper reports costs negligible accuracy. The combination — schedule
search plus 4-bit compression — widens the feasible batch-size space enough to raise maximum
throughput well beyond prior offloading systems.

### Key quantitative results claimed

- **OPT-175B on a single 16GB GPU:** generation throughput of **1 token/s at an effective
  batch size of 144** — presented as the first time that throughput was reached for a model of
  that size on one commodity GPU, and significantly higher than state-of-the-art offloading
  systems of the time.
- **HELM benchmarking:** a 30B model benchmarked on a 16GB GPU across 7 representative
  sub-scenarios in **21 hours** — the "useful work per day on one small machine" framing.
- **Compression:** weights and attention cache at **4 bits** with "negligible accuracy loss"
  (the paper's claim; group-wise quantisation, evaluated on its benchmarks).
- The gains are explicitly **throughput** gains for batched, latency-insensitive workloads;
  single-sequence latency is not the metric FlexGen improves.

### Design lessons for a small native (CPU-first, self-hosted) implementation

- **The schedule is a solvable problem, not a heuristic.** Even a tiny native version can copy
  the shape of the idea: given measured tier sizes and bandwidths (RAM vs local disk vs
  network), decide chunk placement and load order by an explicit cost model, and record the
  decision in the artifact's telemetry. For Cordon's chunk pool this replaces hand-tuned cache
  rules with something auditable and reproducible.
- **Batch/streaming amortisation is the whole trick — and its limit.** Streaming weights only
  pays when each loaded block serves many tokens (large batch or many Moliboo requests sharing
  a father node). For single interactive requests the same streaming is pure latency. A native
  design must therefore measure and report *both* regimes and not claim the batched number for
  the interactive one.
- **4-bit is a storage format, not a compute format — and that's fine.** FlexGen's result
  supports Cordon's existing int4 direction (packed weights decompressed block-by-block at use
  time), provided the proof burden is met: packed weights must never silently inflate into a
  full-precision resident model, which is precisely the ESSENCE-20T milestone check.

---

## 4. RETRO — Borgeaud et al. (ICML 2022)

Source: https://proceedings.mlr.press/v162/borgeaud22a.html
("Improving Language Models by Retrieving from Trillions of Tokens")

### Core mechanism

RETRO (Retrieval-Enhanced Transformer) moves factual knowledge out of the parameters and into
an external database the model consults while generating. The database holds text chunks from
a corpus of **2 trillion tokens**; for each chunk of the input being processed, a **frozen BERT
retriever** finds nearest-neighbour chunks from the database by similarity to the preceding
text. The retrieved chunks are encoded by a differentiable encoder and fused into the
autoregressive decoder through **chunked cross-attention**: the model attends to retrieved
evidence chunk-by-chunk, aligned with the segment of the sequence each retrieval was fetched
for, rather than concatenating raw text into the context. Because the retriever is frozen and
the database is data (not parameters), the knowledge store can in principle be updated,
extended, or audited without retraining the network. RETRO is normally trained from scratch
with retrieval in the loop, but the paper also shows pre-trained transformers can be
**"RETROfitted"** — given retrieval afterwards — and still gain substantially.

### Key quantitative results claimed

- **25× fewer parameters:** with the 2-trillion-token database, RETRO obtained performance
  **comparable to GPT-3 and Jurassic-1 on the Pile** (perplexity) while using **25× fewer
  parameters** than those models.
- **An order of magnitude more data:** the retrieval mechanism lets the model condition on
  roughly **10× more data** than is typically consumed during training — knowledge is read at
  inference time instead of being memorised during training.
- **Downstream transfer:** after fine-tuning, the gains carried to knowledge-intensive
  downstream tasks such as **question answering**.
- **RETROfitting works:** adding retrieval to an already-trained transformer (rather than
  training with retrieval from scratch) still achieved good performance — retrieval can be
  adopted incrementally.

### Design lessons for a small native (CPU-first, self-hosted) implementation

- **This is the strongest evidence in the set for the ESSENCE-20T thesis.** RETRO is the one
  reference that demonstrates a large capability-per-parameter multiplier (≈25×) from
  *architecture*, not from compression of weights: the parameters hold the *skill* of using
  knowledge; the knowledge itself lives outside. That is the design centre of Cordon's
  "intelligence outside model weights" track and of Nodus-backed verified retrieval.
- **Retrieval quality is bounded by the retriever and the index, and both are native-buildable
  at small scale.** A frozen general embedder plus approximate nearest-neighbour search is a
  well-understood, CPU-feasible component (embeddings + an index over content-addressed
  chunks). At Cordon's scale the first version can be small and exact (brute-force over a
  modest chunk store) — correctness and provenance first, ANN performance later.
- **Chunk-aligned fusion beats context stuffing.** RETRO's chunked cross-attention — retrieved
  evidence enters through a dedicated, structured pathway aligned to the text it was retrieved
  for — is a better model than pasting retrieved text into the prompt: provenance per chunk
  stays attached to the computation, which is what AKI verification needs. (A native first step
  can be simpler — attention over a small set of encoded chunk representations — but the
  alignment principle should be kept.)

---

## How the four ideas compose — and their hard limits

### Composition

The four mechanisms are complementary because they attack four *different* terms of the
footprint equation, so a Cordon design can stack them:

- **HyperNetworks shrink what must be *stored* per block of capability:** a shared generator
  plus small per-block embeddings replace large independent weight matrices (generative
  parameter compression).
- **MoE shrinks what must be *computed* per token:** a large pool of specialist blocks exists,
  but only a routed few (plus a shared expert) run for any given token — total capacity and
  active compute are decoupled.
- **FlexGen-style streaming shrinks what must be *resident*:** blocks live in a tiered store
  (fast RAM → local disk → a father/peer node) and are fetched, verified, decompressed, used,
  and evicted under an explicit schedule and cache budget.
- **RETRO shrinks what must be *memorised*:** facts live in a verified external knowledge
  store (Nodus), retrieved and fused at inference; parameters hold skill, not encyclopaedias.

Composed, the picture the ESSENCE-20T programme is testing is: a small shared core, a pool of
content-addressed specialist chunks (some generated on demand by a native generator, some
stored packed), sparse routing over that pool, tiered streaming with bounded cache, and
governed retrieval for knowledge — with GAIA producing candidate knowledge/chunks, AKI
independently validating them, and the Governor controlling promotion and budgets. Each layer's
savings multiply only if each layer's *quality tax* stays small, which is an empirical question
per layer — hence the programme's control-model comparisons and compression curve, measured
generation by generation rather than asserted.

### Known hard limits

- **Information-theoretic floor (all compression, HyperNetworks included).** Arbitrary
  independent weights cannot be retained losslessly at extreme ratios — 20T parameters at
  4 bits is 10 TB, and 1 GB is a 10,000× reduction (~0.0004 bits per original parameter). A
  generator can only reproduce structure that is actually *in* its generator + embeddings;
  whatever real information the large model's weights carry beyond that structure is lost.
  Generative compression therefore works exactly to the extent that useful capability is
  *structured and redundant* — an empirical property, not a guarantee — and every claim must be
  stated as measured capability retention, never as "the same model, smaller."
- **MoE moves the cost, it does not remove it.** Total parameters still have to be stored
  somewhere and routed over some interconnect; routing itself costs compute and can collapse
  or imbalance without careful balancing; at small scale and small batch, sparse models often
  underperform dense ones per wall-clock because expert dispatch overhead dominates. MLA-style
  cache compression helps memory but adds reconstruction compute per step.
- **Streaming is bandwidth-bound and latency-hostile.** FlexGen's own framing concedes the
  trade: throughput for batched work is bought with per-token latency, and if the working set
  thrashes the cache, performance falls off a cliff. A streamed/virtual architecture's honest
  metrics are therefore the full physical set — stored bytes, peak RAM, bandwidth, latency,
  energy — measured separately for interactive and batched regimes.
- **Retrieval is only as good as its index and its corpus.** RETRO's gains depend on the
  database actually containing the needed knowledge, the retriever surfacing it, and the model
  using it faithfully; retrieval adds latency and a large (if cheap-per-byte) external store
  whose bytes still count in the total system footprint. Unverified or poisoned retrieval
  content is an attack and error surface — which is why, in the Cordon design, retrieved
  knowledge enters only through GAIA-production + AKI-validation governance, and why the
  frozen evaluation sets must never be reachable as retrieval/training material.
- **Composition compounds taxes.** Each mechanism individually reports a modest quality cost
  at its demonstrated scale. Stacked, the costs can interact (generated experts, sparsely
  routed, 4-bit packed, retrieval-dependent) in ways no single paper measures. The only known
  way to find out is the programme's own method: a verified dense control, one mechanism at a
  time, essence proofs at every step, scale increased only after AKI establishes capability
  preservation.

---

*Sources: the four papers above (abstracts), plus freely accessible summaries of the
HyperNetworks paper's result tables and the DeepSeek-V3 technical report (expert counts,
MLA cache figures, training cost, benchmark table) as retrieved 2026-12-26. Figures are the
original authors' reported results under their evaluation conditions.*
