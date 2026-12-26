# Cordon — 100-Section Engineering Specification Map

Index of Andrei's *Cordon Complete 100 Page Architecture and Engineering Specification* (v1.0 draft, December 2026), stored in full at `docs/spec/engineering-spec.pdf`. Every section follows the same contract shape: scope, normative requirements, implementation detail, acceptance tests, risks and a decision gate. This map is the programme's work index — phases in `ROADMAP.md` cite section numbers from here.


## Chapter 01 — Founding Charter

- **001** — Why AI-native programming exists
- **002** — Language versus framework boundaries
- **003** — Native-only model provenance
- **004** — Design principles and explicit non-goals
- **005** — Success criteria and falsifiable claims

## Chapter 02 — Research Landscape

- **006** — Python and CPython internals
- **007** — PyTorch autograd and dispatcher
- **008** — JAX tracing and XLA compilation
- **009** — DeepSeek and open frontier-class references
- **010** — Evidence limits and research methodology

## Chapter 03 — Language Surface

- **011** — Lexical rules and source encoding
- **012** — Modules packages and imports
- **013** — Functions traits generics and effects
- **014** — Model train evaluate improve declarations
- **015** — Diagnostics formatting and ergonomics

## Chapter 04 — Type And Memory System

- **016** — Static types and shape types
- **017** — Tensor ownership and zero-copy
- **018** — Borrowing lifetimes and alias analysis
- **019** — Allocation budgets and device memory
- **020** — Unsafe operations and FFI isolation

## Chapter 05 — Compiler Frontend

- **021** — Lexer and concrete syntax tree
- **022** — Parser and error recovery
- **023** — Symbol resolution and namespaces
- **024** — Type inference and constraint solving
- **025** — Compiler test corpus and stability

## Chapter 06 — Intermediate Representations

- **026** — High-level model graph IR
- **027** — Differentiation and gradient IR
- **028** — Shape and layout specialization
- **029** — Low-level buffer and kernel IR
- **030** — IR serialization verification and evolution

## Chapter 07 — Training As A Language Primitive

- **031** — Native training declaration semantics
- **032** — Forward backward and autograd
- **033** — Optimizers schedules and gradient scaling
- **034** — Data loaders and token packing
- **035** — Checkpoint restart and deterministic replay

## Chapter 08 — Distributed Training

- **036** — Data parallel and optimizer sharding
- **037** — Tensor and pipeline parallelism
- **038** — Collectives topology and network transport
- **039** — Fault tolerance and elastic workers
- **040** — Scaling measurement and cost controls

## Chapter 09 — Original Model Architectures

- **041** — Transformer reference architecture
- **042** — Attention alternatives and sparse routing
- **043** — Mixture of experts and conditional compute
- **044** — Long context and external memory
- **045** — Architecture search and controlled novelty

## Chapter 10 — Data And Tokenizer Engine

- **046** — Corpus intake and licensing
- **047** — Deduplication filtering and provenance
- **048** — Tokenizer training and vocabulary policy
- **049** — Mixture scheduling and curriculum
- **050** — Contamination prevention and data audits

## Chapter 11 — Native Evaluation

- **051** — Training metrics versus capability
- **052** — Reasoning and coding evaluation
- **053** — Safety robustness and calibration
- **054** — Statistical uncertainty and holdouts
- **055** — Benchmark governance and release gates

## Chapter 12 — Continuous Improvement

- **056** — Observation and failure taxonomy
- **057** — Experiment proposals and budgets
- **058** — Candidate training and ablations
- **059** — Independent evaluation and promotion
- **060** — Rollback drift monitoring and audit trails

## Chapter 13 — Inference And Serving

- **061** — Native-only cmodel loader
- **062** — Prefill decode and KV cache
- **063** — Batching scheduling and streaming
- **064** — Structured output and tool interfaces
- **065** — Serving reliability and resource quotas

## Chapter 14 — Efficiency Engineering

- **066** — Quantization-aware training and post-training
- **067** — Pruning sparsity and activation control
- **068** — Kernel fusion memory bandwidth and layouts
- **069** — Energy thermal and latency profiling
- **070** — One-gigabyte research target and feasibility

## Chapter 15 — Hardware Backends

- **071** — CPU vectorization and LLVM
- **072** — CUDA and GPU kernel strategies
- **073** — Metal and Apple silicon targets
- **074** — ARM mobile and embedded deployment
- **075** — Portable correctness and backend parity

## Chapter 16 — Native Model Format

- **076** — cmodel package anatomy
- **077** — Compiler and training provenance
- **078** — Checkpoint lineage and signatures
- **079** — Compatibility and reproducible builds
- **080** — Integrity policy and import restrictions

## Chapter 17 — Security And Governance

- **081** — Threat model and supply-chain trust
- **082** — Dataset poisoning and privacy boundaries
- **083** — Training sandbox and artifact isolation
- **084** — Evaluation integrity and model approvals
- **085** — Human control and incident response

## Chapter 18 — Developer Ecosystem

- **086** — Repository layout and build system
- **087** — CLI package manager and lockfiles
- **088** — Standard library and first-party AI APIs
- **089** — Language server debugger and profiler
- **090** — Documentation examples and compatibility

## Chapter 19 — Engineering Roadmap

- **091** — First compiler and hello-world
- **092** — First differentiable tensor program
- **093** — First tiny transformer trained natively
- **094** — First distributed run and benchmark
- **095** — Release milestones staffing and funding

## Chapter 20 — Research Strategy And Decisions

- **096** — Competing against frontier capabilities
- **097** — Compute-normalized experimental design
- **098** — Open problems and negative results
- **099** — Architecture decision records and gates
- **100** — Ten-year vision and final specification
