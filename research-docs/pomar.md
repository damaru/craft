# Research Report: Pomarlang (`bbodi.github.io/pomarlang`) vs SafeC

Date: 2026-12-15
Subject: [Pomarlang](https://bbodi.github.io/pomarlang/) by Bence Bódik (`bbodi`)
Goal: Extract actionable language, library, compiler-engineering, and tooling lessons for SafeC.

---

## 1. Executive Summary

Pomarlang is a small, fast-compiling systems programming language implemented in C99 that compiles to native machine code or `wasm32` (via a tiny backend, `tinygen`). It shares SafeC's core instincts — flat memory, zero hidden runtime magic, explicit arenas, explicit error exits, and C99 implementation discipline — while making several sharper, more radical trade-offs:

1. **Strictly linear `own` types** instead of affine `Drop` / `defer` (resources must be explicitly consumed on every path, e.g. `os::close(own file)`).
2. **Mandatory call-site effect/mutation marks** (`set`, `mut`, `own`, `#alloc`, `#unsafe`, `orelse`) so every side effect is locally greppable without jumping to definitions.
3. **Bounded arenas with scratch scopes** (`temp_begin()` / `temp_end()`) so hot loops never touch the OS allocator.
4. **Extreme compiler speed** (~50,000 LOC in ~48 ms / ~48 MB RAM) via flat 16-byte index-based AST arrays and a single checking walk per function.
5. **Minimal batteries-included toolchain** (`pomar fmt`, `pomar-lsp`, `pomar test`, and **`pomar api`** showing public signatures alongside explicit cost/allocation/panic contracts).

Three of these ideas translate directly into high-value, zero-runtime additions to SafeC — captured in three companion proposals:
- [`spec/proposals/safec-api-cli.md`](../spec/proposals/safec-api-cli.md) — `safec api` over `.sci` interfaces.
- [`spec/proposals/arena-scratch-checkpoints.md`](../spec/proposals/arena-scratch-checkpoints.md) — borrow-checked scratch scopes in `std/arena`.
- [`spec/proposals/must-consume-linear-types.md`](../spec/proposals/must-consume-linear-types.md) — opt-in `pragma(must_consume)` for fallible-teardown resources.

---

## 2. Side-by-Side Comparison

| Dimension | Pomarlang | SafeC | Assessment for SafeC |
|---|---|---|---|
| **Ownership model** | Strictly **linear** `own` (linear bitset walk; every path must consume explicitly; no implicit `Drop` or `defer`) | **Affine** `own(T)` + `Drop` + block-scoped `defer` / `defer (e)` + static edge-inserted drops (zero drop flags) | SafeC's affine default is far more ergonomic for everyday code; opt-in linear `pragma(must_consume)` captures Pomar's key benefit (fallible `close()`/`commit()`) without forcing manual teardown everywhere |
| **Memory & arenas** | Explicit `#alloc` for OS allocation; fixed-capacity `mem::Arena` + `temp_begin()`/`temp_end()` scratch scopes | `box`/`box_zeroed`, `std/arena` (`Arena.alloc`/`reset`), `Rc`/`Arc`, opt-in `gc(T)` | SafeC's `std/arena` is already borrow-checked (`E001`/`E011`), making use-after-reset impossible; adding a borrow-checked scratch checkpoint brings Pomar's loop-scratch ergonomics with static safety |
| **Call-site visibility** | Every assignment (`set`), mutable borrow/receiver (`mut`), move (`own`), OS alloc (`#alloc`), `unsafe` (`#unsafe`), and error exit (`orelse`) is marked at the call site | Borrows (`^x`), errors (`?`/`or`/`or else`), `unsafe { ... }`, closure captures (`use [^x]`), and `box`/`gc.new` are explicit; `x = 1` and `xs.sort()` stay C-like | SafeC already hits a strong readability/explicitness balance; adding `set` on every assignment would hurt C familiarity for minimal gain |
| **Error handling** | Explicit `orelse` exits; panic/cost annotations surfaced by `pomar api` | `Result(T, E)` (`T or E`), `?`, `ErrFrom`, `or` / `or else (e) { ... }`, `defer (e)` vs `trap(msg)` | SafeC's error ergonomics (`ErrFrom`, `defer (e)`, `ErrObj`) are strictly richer |
| **Verification** | Cost and panic contracts inspected by `pomar api` | Integrated `requires`/`ensures`/`old(x)`, `by test`, constructive `by proof`, `--require` gate, independent `judge` | SafeC is much stronger on formal verification; surfacing `.sci` capability & contract summaries via `safec api` closes the discoverability gap |
| **Backend** | Custom tiny native / `wasm32` codegen (`tinygen`) | Portable C99 lowered to `gcc`/`clang`/`msvc` + `cinclude` | C99 gives SafeC immediate portability, mature optimization, and zero-bridge C interop; `wasm32` via `clang --target=wasm32` + freestanding preset is already reachable |
| **Compiler speed & IR** | C99, flat 16-byte AST array, single checking pass (~50k LOC / 48 ms / 48 MB) | C99 compiler, 8-step pipeline, `.sci` separate compilation | Pomar's data-oriented IR layout (flat arena arrays, compact node structs) is an excellent engineering benchmark for `compiler/` |
| **CLI & tooling** | `fmt`, `lsp`, `test`, `api` | `check`, `compile`, `build`, `link`, `test`, `--json`, `--demangle`, `--explain-drops`, `--judge` | Adding `safec api` (and eventually `safec fmt` / LSP) directly improves both developer and LLM/agent workflows |

---

## 3. Deep Dive on Key Takeaways

### 3.1 `pomar api` → Surfacing SafeC's `.sci` Interfaces (`safec api`)
Pomar's `pomar api` prints a module's public signatures alongside its allocation/panic contracts. SafeC **already computes and stores** even richer metadata in every unit's `.sci` interface (`spec/modules-and-tooling.md` §5):
- Every `pub` type, constant, function, method, requirement, and satisfaction;
- Per-function transitive binding/capability summaries (`alloc`, `gc`, `os`, `fs`, `net`, `time`, `c_setjmp`, etc.);
- Every `requires`/`ensures` contract and `theorem` discharge status (`proved`, `tested`, `runtime`, `assumed`, `open`).

Today, none of this is directly queryable as a clean summary for developers or coding agents (only raw `--dump-sci`). A `safec api` subcommand (with `--json` support) makes SafeC's static guarantees immediately visible without reading implementation files.

### 3.2 Bounded Arenas & Scratch Scopes (`temp_begin` / `temp_end`)
Pomar encourages allocating once at startup and running inner loops strictly inside fixed-capacity arenas with temporary scratch scopes. SafeC's `std/arena` currently supports `Arena.new`, `alloc`, `alloc_slice`, and whole-arena `reset()`. Adding a **scoped scratch checkpoint** (`arena.with_scratch(...)` or a borrow-checked `Scratch` guard) lets hot loops rewind temporary allocations after each iteration while keeping SafeC's compile-time guarantee that no pointer from the scratch scope escapes past the rewind.

### 3.3 Linear (`must_consume`) vs Affine (`Drop`) Resources
In affine languages (Rust, SafeC), `Drop.drop(self: ^T) -> void` cannot return a `Result`. For resources whose teardown can meaningfully fail — flushing a `BufWriter`, closing a `File` on NFS, committing or rolling back a database `Tx`, joining a `Task` handle — silent `Drop` either swallows errors or traps.

Pomar's strictly linear `own` solves this by making **every** resource linear, at the cost of manual teardown boilerplate on every early return. SafeC can get the best of both worlds with an **opt-in `pragma(must_consume)`** on specific structs/enums:
- Ordinary owners (`own(T)`, `Vec`, `String`, `MutexGuard`) stay affine with automatic LIFO `Drop`.
- Types marked `pragma(must_consume)` (non-`Drop`, non-`Copy`) **must** be explicitly consumed by a by-value method (`f.close()?`, `tx.commit()?`, `tx.rollback()`) along every reachable exit path — including `?`, `break`, and `return`.
- Because SafeC's borrow checker (`spec/borrow-checker.md`) already tracks exact per-path ownership states (`Owned` / `Moved`) with zero drop flags, enforcing "must not be `Owned` at scope exit or join" is a small, clean check in Step 5.

### 3.4 What NOT to Adopt from Pomarlang
- **Mandatory `set` / `mut` / `#alloc` call-site marks:** Requiring `set x = x + 1;` and `mut xs.sort()` on every line diverges sharply from C's syntax and readability. SafeC's existing explicitness (`^x`, `?`/`or`, `unsafe`, `use [^x]`, `box`) plus `.sci` capability summaries (and optionally `safec api` / `noalloc`) achieves auditability without syntactic clutter.
- **Replacing `Drop` / `defer` with universal linearity:** Manual cleanup on every `?` / `return` path is error-prone and noisy for memory buffers, locks, and guards. Keep affine `Drop` + `defer` as the default.
- **Dropping C99 for a custom backend:** C99 lowering is a foundational strength of SafeC (portability, `cinclude`, `gcc`/`clang` optimization, `#line` debugging). Keep C99 as the primary backend.

---

## 4. Companion Proposals

1. [`spec/proposals/safec-api-cli.md`](../spec/proposals/safec-api-cli.md) — `safec api` command for inspecting unit signatures, capability summaries, and proof/contract statuses.
2. [`spec/proposals/arena-scratch-checkpoints.md`](../spec/proposals/arena-scratch-checkpoints.md) — Borrow-checked scratch scopes / checkpoints in `std/arena`.
3. [`spec/proposals/must-consume-linear-types.md`](../spec/proposals/must-consume-linear-types.md) — Opt-in `pragma(must_consume)` linear resource types for fallible teardown.
