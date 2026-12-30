# Cordon Language — v0.1 Specification

*The implemented subset. Everything here is enforced by the compiler in
`compiler/` and covered by `tests/`. Constructs the specs propose but v0.1
does not yet implement are listed at the end, plainly.*

## Files

- `.cor` — Cordon source (UTF-8, indentation-independent, `//` comments)
- `Cordon.toml` — package metadata *(format: Phase A remainder)*
- `.cmodel` — native model bundle *(format: ch.16, Phase D)*
- `.cmod` — compiled module *(later phase)*

## Declarations

```cordon
fn name(param: Type, ...) -> Type { ... }     // function
struct Name { field: Type; ... }              // record type
model Name { field: value; ... }              // AI: model architecture
train Name { property: value; ... }           // AI: training lifecycle
evaluate Name { suite: "..."; }               // AI: evaluation gate
improve Name { ... }                          // AI: governed improvement (Phase F)
deploy Name { ... }                           // AI: deployment (later phase)
```

`train` / `evaluate` / `improve` / `deploy` must reference a declared
`model`. Duplicate declarations and duplicate properties are errors.

### Model field constraints (checked in v0.1)

- `vocab`, `layers`, `width`, `heads` must be integer literals.
- When both present: `width % heads == 0` (constraint `hidden % heads == 0`,
  Master Spec §06).

## Types

Scalars: `i64`, `i32`, `u8`, `f64`, `f32`, `bool`, `string`, `void`.
Tensor types parse in type position — `Tensor<f32, [batch, sequence, hidden]>`
— with symbolic dimension names; shape *execution* semantics are Phase C.

## Statements

`let x: T = expr;` (immutable), `var x: T = expr;` (mutable), assignment
(`x = expr;` — error on a `let`), `return expr;`, `if cond { } else { }`,
`while cond { }`, `for i in start..end { }` (end exclusive),
`parallel for i in start..end { }` (OpenMP), `break;`, `continue;`,
expression statements.

## Expressions

Literals (int, float incl. `3e-4`, string with escapes, `true`/`false`),
identifiers, calls with positional and named arguments
(`adamw(lr: 3e-4)`), indexing, unary `-` / `!` / `~`, binary
`* / % + - << >> < <= > >= == != & ^ | && ||` with conventional precedence.

## Semantics enforced by the checker (v0.1)

- Undefined variables and functions are errors, with file:line:col.
- Calls to declared functions must match arity.
- Return values must match the declared return type when inferable
  (numeric widening i64↔f64 family is permitted).
- `if` / `while` conditions must be `bool` when inferable.
- String arithmetic is rejected except string `+` string.
- A `let` array is immutable: element assignment, `push` and
  `truncate` are check errors (declare the array with `var`).
- `to_i64` / `to_f64` return `0` / `0.0` when the string is not a
  number. Callers that need a hard parse failure must validate the
  input themselves; checkpoint and field parsers rely on the zero
  fallback.

## Builtins

Scalars (v0.1): `print(...)`, `len(x)`, `abs(x)`, `sqrt(x)`.

Tensors (v0.2, Phase C): array literals (`[1.0, 2.0]`, nested for matrices)
build plain lists; `tensor(list)` makes a Tensor; `matmul(a, b)`,
`relu(t)`, `tsum(t)`, `tmean(t)`, `shape(t)`, `tdata(t)` (Tensor → nested
list). Tensor `+ - * /` delegate to the runtime's broadcast semantics.
Shapes are validated at runtime in v0.2; static shape checking and
language-level `backward` arrive in later slices (see ROADMAP Phase C
limits). The full differentiable library (autograd, AdamW, SGD) lives in
`runtime/` and is exercised directly by `tests/tensor_proofs.cor`.

## Execution (v0.3, self-hosted)

The compiler is written in Cordon (`compiler/cordon.cor`, ADR-003).
`cordon build` transpiles the Cordon-S subset plus the scalar language
to C++20 and builds a **native binary**; `cordon run` is build + execute.
A direct native backend (LLVM, Master Spec §07) is later work.

v0.3 language additions over v0.1: struct literals and field access,
assignment to array elements and struct fields, array literals, and the
bootstrap semantics documented in `docs/BOOTSTRAP.md` (aggregate
parameters by reference; string indexing yields a byte value; struct
literals need parentheses inside `if`/`while` conditions).

v0.4 additions (driven by the Phase C runtime, `runtime/tensor.cor`):
`global name: Type = <literal>;` declarations; `var` parameters
(mutable references — plain aggregate parameters are const references);
multi-file programs (several `.cor` files merge into one program);
`pow`, `cos`, `sin`, `ln` builtins. Tensor values in v0.4 are handles
(i64) into the runtime's autograd tape — see `runtime/tensor.cor`.

`cordon build`/`run` on a program containing `train` or `improve`
declarations **refuses with an explicit diagnostic** naming Phase D.
Checked is not executed, and the toolchain never pretends otherwise.

v1.10 additions (Foundation): type `u8` and `Array<u8>`; bitwise
operators `& | ^ ~ << >>`; `for` / `parallel for` range loops;
builtins `exp`, `read_bytes`, `write_bytes`, `zeros_f32`, `zeros_i64`,
`zeros_u8`, `hw_threads`. The compiler source itself stays inside the
bootstrap subset so the seed can still light the first build.

Networking (TCP): `net_listen(port) -> i64` listens on all interfaces
(INADDR_ANY); `net_accept(lfd) -> i64` accepts a connection (accepted
sockets get a 5-second receive timeout); `net_read(fd, max_bytes) ->
string`; `net_write(fd, data) -> i64`; `net_close(fd) -> i64`. Two
further builtins serve local / client use:

- `net_listen_local(port) -> i64` — identical to `net_listen` except it
  binds 127.0.0.1 only, so the listener is reachable from this host
  alone. Returns the listening fd, or -1 on failure.
- `net_connect(host, port) -> i64` — TCP client connect to `host`
  (an IPv4 literal such as `"127.0.0.1"`, or the name `"localhost"`,
  resolved via `getaddrinfo`). The connected socket gets 5-second
  send/receive timeouts and SIGPIPE is ignored. Returns the connected
  fd, or -1 on failure (for example a closed port).
- `net_listen_unix(path) -> i64` — Unix-domain stream listener. Any
  stale socket at `path` is unlinked, the socket is created under a
  0077 umask and chmodded 0600, and the returned fd is used with
  `net_accept`, `net_read`, `net_write` and `net_close` exactly like
  a TCP listener. Returns -1 on failure.
- `net_connect_unix(path) -> i64` — Unix-domain stream client with
  the same 5-second send/receive timeouts as `net_connect`.
- `net_peer_name(fd) -> string` — the peer address of an accepted or
  connected socket (`"127.0.0.1"` for loopback TCP, `"unix"` for a
  Unix-domain socket, or `""` when unavailable).
- `now_epoch_ms() -> i64` — wall-clock Unix epoch milliseconds, for
  provenance and rate windows; `now_ms()` remains the monotonic
  clock for intervals and must not be presented as epoch time.

## Not yet in v0.1 (spec-proposed, unimplemented)

Traits/generics/effects checking,
ownership/borrow enforcement, `@memory(...)` budget contracts, modules and
imports, pattern matching, the REPL, formatter, LSP. Each arrives with its
phase and its tests — or it does not arrive.
