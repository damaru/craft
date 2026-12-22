# Craft

**Craft** is a systems programming language built on C's mental model that compiles to portable **C99**. It keeps C's direct control over memory layout, explicit allocation, and zero-hidden-runtime workflow, while replacing C's unsafe, implicit, and inconsistent parts with:

- **Static memory safety without hidden runtime state** — affine ownership (`own(T)`), non-lexical shared (`&x`) and exclusive (`^x`) borrows, static edge-inserted drops (zero drop flags), explicit `Arena`, `Rc`/`Arc`, and opt-in Boehm `gc(T)`.
- **Explicit, predictable semantics** — fixed-width integers with wrapping overflow (no signed-overflow UB), checked bounds/division/shifts that trap cleanly, no implicit numeric conversions (`as` required), and `Zeroable`-checked initialization.
- **No C preprocessor** — hygienic `macro` / `comptime fn` metaprogramming with typed `quote { ... }` splices, compile-time `when`, reflection (`std/meta`), and derives (`std/derive`), plus direct C header interop via `cinclude(...)` and `extern "C"`.
- **Generics, requirements & sized trait objects** — parenthesized compile-time parameters `(T: type, a: lifetime, const N: usize)`, `requirement`/`satisfy` with modular coherence, and two-pointer `dyn_ref`/`dyn_mut`/`dyn_own` trait objects (no `?Sized` / DST complexity).
- **Value-based error handling** — `Result(T, E)` (sugar `T or E`) and `Option(T)` with `?`, `or` / `or else (e) { ... }`, and block-scoped `defer` / error-only `defer (e) { ... }`. No exceptions or hidden unwinding.
- **Colour-free structured concurrency** — lexical `scope [timeout(...)] { ... }`, `start` (fail-fast) and `spawn` (handle-owned), scoped stack borrows (`ref(s, T)`, disjoint `mut(s, T)`), `Send`/`Sync`, `select`, channels, and atomics — no `async`/`await`.
- **Integrated contracts & machine-checked proofs** — `requires(...)`, `ensures((r) => ...)`, `theorem`, and explicit discharge modes (`by proof`, `by test(...)`, `by assume(...)`, `by check(...)`), erased before C99 emission and independently verifiable by `craft --judge`.

---

## Read the Book

The best way to learn Craft is **[The Craft Programming Language](book/index.md)** in [`book/`](book/):

- **[Table of Contents](book/index.md)** — 12 chapters covering syntax, ownership & borrowing, memory, errors, generics, metaprogramming, contracts & proofs, structured concurrency, unsafe/FFI, and tooling.
- **[Chapter 1: A Tutorial Introduction](book/ch01-introduction.md)** — start here for a hands-on walkthrough.
- **[Craft Quick Reference & Grammar](book/llm-guide.md)** — single-page condensed reference, C/Rust/Go/C++ differences, canonical idioms, and complete EBNF grammar (useful for both humans and coding agents).
- **[Compiler Error Reference](book/appendix-c-error-reference.md)** — `E001`–`E617` diagnostics with causes and fixes.

---

## A Taste of Craft

```craft
use io   = include(std/io.craft);
use rw   = include(std/rw.craft);
use meta = include(std/meta.craft);
use libc = cinclude("math.h");                     // Direct C header ingestion (no C preprocessor)

// 1. Safe by default, explicit `unsafe` for C FFI and raw pointers
pub fn hypot_safe(x: f64, y: f64) -> f64 {
    unsafe { return libc.sqrt(x * x + y * y); }    // Foreign calls stay confined to `unsafe`
}

// 2. Ownership (`own`), non-lexical borrows (`&` shared, `^` exclusive), and static drops
pub struct Buf {
    pub ptr: ptr u8,
    pub len: usize,
}

fn buf_drop(self: ^Buf) -> void {
    unsafe { if self.ptr != null { free(self.ptr); } }
}
satisfy Drop(Buf) { const drop = buf_drop; }       // Static edge-inserted drop (no drop flags)

fn update_pair(a: ^i32, b: &i32) -> void {         // Exclusive `^` + shared `&`, checked statically
    *a += *b;
}

// 3. Generics, `requirement` / `satisfy`, and algebraic rules (`theorem`)
pub requirement Monoid(T: type) {
    fn empty() -> T;
    fn combine(a: T, b: T) -> T;
    theorem left_id(x: T) -> eq(T, combine(empty(), x), x);
}

// 4. Hygienic `macro` & `comptime fn` with `quote`, `meta.Tokens`, `meta.block!`, and `when`
macro log_all(xs: ...expr) -> stmt {
    var calls = meta.Tokens.new();
    for x in xs {
        calls.push(quote { io.println($x); });     // Preserves caller hygiene & source spans
    }
    return meta.block! { $calls };
}

comptime fn word_bits() -> usize {
    when (sizeof(usize) == 8) { return 64; } else { return 32; }
}

// 5. Contracts, termination (`decreases`), and machine-checked proofs (erased before C99)
fn clamp_inc(n: u32) -> u32
    requires(n < 100)
    ensures((r) => r == n + 1) by test(all())
{
    return n + 1;
}

fn countdown(var n: u32) -> u32 {
    while n > 0 decreases(n) {
        n -= 1;
    }
    return n;
}

theorem flip2(b: bool) -> eq(bool, !(!b), b) {
    match b {
        true  => { return refl(); }
        false => { return refl(); }
    }
}

// 6. Value-based errors (`T or E`, `?`, `defer (e)`) & colour-free structured concurrency
fn load_size(path: str) -> usize or rw.IoErr {
    const raw = io.read_file(path)?;
    defer (e) { io.eprintln("load failed"); }      // Runs only on the error exit path
    return Ok(raw.len());
}

fn parallel_sum(data: []i32) -> i64 {
    const mid = data.len() / 2;
    scope timeout(5s) {                            // Structured scope: no async/await
        const left = start sum_slice(data[..mid]); // Borrows stack slice safely across threads
        const right = sum_slice(data[mid..]);
        return (left.join() or 0) + right;
    }
}
```

---

## Building & Testing

The Craft compiler (`compiler/`) is written in strict C11 (`-std=c11 -Wall -Wextra -Wpedantic -Werror`) with AddressSanitizer and UndefinedBehaviorSanitizer enabled by default.

```sh
# Build the compiler (build/craft) and helper tools
make -C compiler

# Build the compiler plus the C99 runtime archive (build/libcraft.a)
make -C compiler build

# Run the full test suite (unit, conformance, CLI, and fragment tests)
make -C compiler test

# Verify the book (links, example sync, retired-syntax lint, parse-only)
bash book/verify.sh
```

For targeted test runs and the full CI matrix (`gcc`/`clang` × debug/release):

```sh
make -C compiler test-unit                  # C unit tests
make -C compiler test-conf                  # Conformance suite
sh compiler/tests/run.sh -j 8               # Parallel conformance run
sh compiler/ci.sh                           # Full CI matrix
```

---

## Repository Layout

| Path | What it is |
|---|---|
| [`book/`](book/) | **The Craft Programming Language** book (mdBook), standalone verified examples (`book/examples/`), and the single-page [Quick Reference & Grammar](book/llm-guide.md). |
| [`spec/`](spec/) | **Normative language specification**: [`language.md`](spec/language.md), [`grammar.md`](spec/grammar.md), [`borrow-checker.md`](spec/borrow-checker.md), [`rules.md`](spec/rules.md), [`generics.md`](spec/generics.md), [`memory.md`](spec/memory.md), [`errors.md`](spec/errors.md), [`concurrency.md`](spec/concurrency.md), [`bindings.md`](spec/bindings.md), [`modules-and-tooling.md`](spec/modules-and-tooling.md), [`stdlib.md`](spec/stdlib.md), [`dyn.md`](spec/dyn.md), and [`proposals/`](spec/proposals/). |
| [`compiler/`](compiler/) | The C11 `craft` compiler (`src/`), C99 runtime (`runtime/`), prelude (`prelude/`), stdlib (`std/`), tools (`tools/`), architecture & testing docs (`docs/`), and test suites (`tests/`). |
| [`docs/`](docs/) | Compiler design documents (`docs/design/`) and milestone implementation plans (`docs/plans/`). |
| [`ext-tests/`](ext-tests/) | External C/Clang/GCC/Zig test suites ported to Craft. |
| [`research-docs/`](research-docs/) | Non-normative background notes and design surveys. |

---

## Status & Conventions

- **Specification:** Normative text lives in [`spec/`](spec/). Where code or older documents disagree with `spec/`, the specification takes precedence. Design decisions are logged in [`spec/language.md`](spec/language.md) Annex A and [`spec/rules.md`](spec/rules.md); spec ambiguities encountered during compiler implementation are tracked in [`compiler/docs/spec-issues.md`](compiler/docs/spec-issues.md).
- **Compiler:** Actively developed in [`compiler/`](compiler/) across milestones M0–M10 (see [`compiler/docs/architecture.md`](compiler/docs/architecture.md) and [`compiler/docs/testing.md`](compiler/docs/testing.md)).
