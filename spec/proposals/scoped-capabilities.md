# Proposal: Scoped Capabilities (`using` and `provide`)

Status: **Adopted and implemented (2026-12-20)** — `using (...)` clause parsing/desugaring implemented in `syntax/parse_item.c` (`types/ok_using_clause.sc`).
Amends: `spec/language.md` §1.4 (contextual words), §6.1–§6.3 (functions), §7.6 (closures); `spec/grammar.md` §2.3 (`fn_sig`), §2.6 (`block_stmt`); `spec/generics.md` §5 (`dyn_ref`/`dyn_mut`); `spec/borrow-checker.md` §10; `spec/concurrency.md` §3 (`scope`/`Send`/`Sync`); `spec/modules-and-tooling.md` §5 (`.sci` interfaces).
Source: Effect-TS `R` / `Layer` (`effect.website`), Scala 3 `using` clauses, Odin `context`, Zig explicit allocators, SafeC `requirement` / `satisfy` / `dyn_ref`.

---

## 1. Problem

SafeC already solves most of what effect libraries (such as Effect-TS) exist to add to other languages:

| Concern | SafeC today |
|---|---|
| Typed recoverable errors vs defects | `Result(T, E)` (`T or E`), `?`, `ErrFrom` vs `trap(msg)` |
| Deterministic resource teardown | `own(T)`, `Drop`, block-scoped `defer` and `defer (e)` |
| Structured concurrency & cancellation | `scope timeout(...)`, `start`/`spawn`, `Cancelled`, `select` |
| Static binding/capability tracking | Per-function `.sci` summaries (`E214`) |

What SafeC lacks is **ergonomic, lexically scoped capability injection** — Effect-TS's `R` (Requirements) and `Layer` model:

1. **Deterministic testing & simulation:** swapping `SystemClock`, `OsEntropy`, `StderrLogger`, or a database handle for fakes/mocks without global `var` state (`unsafe`, racy) and without threading 4–6 extra parameters through every intermediate function.
2. **Freestanding & custom allocators:** passing a scoped `Allocator` or `Arena` down a subsystem call tree without polluting every signature.
3. **Why not algebraic effects / resumable handlers (Koka, OCaml 5)?** Resumable delimited continuations require stack switching, heap frames, or CPS transforms — incompatible with SafeC's flat C99 stack frames, zero-runtime guarantee, and static LIFO `Drop`/`defer` analysis.
4. **Why not override `satisfy`?** `satisfy` is type-indexed and globally coherent (`E506`/`E507`). Breaking coherence would break container invariants (`Map(K, V)` hashing) and separate compilation.

---

## 2. Design Overview

Services are **ordinary `requirement`s**; implementations are **ordinary `satisfy` blocks on distinct concrete types** (coherence untouched). Two small lexical forms connect them:

- **`using (...)`** on a function signature declares required capabilities (`R`).
- **`provide (...) { ... }`** supplies concrete values for a lexical block (`Layer`).

```safec
pub requirement Clock(T: type) {
    fn now_ms(self: ref(T)) -> u64;
}

pub requirement Logger(T: type) {
    fn log(self: mut(T), msg: str) -> void;
}

pub struct SystemClock {}
satisfy Clock(SystemClock) { const now_ms = sys_now_ms; }

pub struct FakeClock { pub fixed: u64 }
satisfy Clock(FakeClock) { const now_ms = fake_now_ms; }

fn record_event(name: str) -> void
    using (clk: &Clock, log: ^Logger)
{
    const ts = clk.now_ms();
    log.log(name);
}

fn handle_request(path: str) -> usize or AppErr
    using (clk: &Clock, log: ^Logger)
{
    record_event(path);   // clk and log forwarded automatically
    return Ok(path.len);
}
```

At a boundary (`main`, a request handler, or a `test`):

```safec
fn main() -> i32 {
    const clk = SystemClock {};
    var log = StderrLogger.new();

    provide (&clk as Clock, ^log as Logger) {
        const n = handle_request("/health") or else (e) { return 1; };
        return n as i32;
    }
}

test "deterministic timestamp" {
    const clk = FakeClock { fixed: 1000 };
    var buf = BufLogger.new();

    provide (&clk as Clock, ^buf as Logger) {
        handle_request("/test") or else (e) { trap("unexpected err"); };
    } // NLL ends the Mut loan on `buf` at block exit
    expect_eq(buf.lines(), 1);
}
```

### Layers Are Just Constructors + `Drop`

Effect-TS's `Layer<Out, Err, In>` (a fallible, resourceful service builder that depends on other services) requires **no new construct** in SafeC:

```safec
fn DbPool.connect(url: str) -> DbPool or DbErr
    using (clk: &Clock, log: ^Logger)
{ ... }

// Usage:
provide (&clk as Clock, ^log as Logger) {
    const db = DbPool.connect("postgres://...")?;
    provide (&db as Db) {
        serve_all()?;
    }
} // `db` drops deterministically (Drop) before `log` and `clk`
```

---

## 3. Syntax and Grammar

`using` and `provide` are **contextual words** (`spec/language.md` §1.4), avoiding any breakage of existing identifiers:

```ebnf
fn_sig         = "(" [ param_list ] ")" [ result ] [ where_clause ] [ using_clause ] { contract } ;
using_clause   = "using" "(" cap_param { "," cap_param } [ "," ] ")" ;
cap_param      = ident ":" ( "&" | "^" ) dyn_bound ;        (* e.g. clk: &Clock, clk: &Clock + Sync, log: ^Logger *)

block_stmt     = ... | provide_block ;
provide_block  = "provide" "(" cap_bind { "," cap_bind } [ "," ] ")" block ;
cap_bind       = expr "as" path ;                           (* e.g. &clk as Clock, ^buf as Logger *)
```

---

## 4. Semantics

### 4.1 Desugaring and Resolution
1. **Capability parameters:** In `using (clk: &Clock, log: ^Logger)`:
   - `clk: &R` desugars to an implicit parameter `clk: dyn_ref(a, R)` with a fresh lifetime `a` (object-safe requirement `R`, `spec/generics.md` §5).
   - `log: ^R` desugars to an implicit parameter `log: dyn_mut(a, R)`.
   - Inside the function body, `clk` and `log` are ordinary immutable local bindings of those types.
2. **Lookup by requirement:** At a call `callee(args)` whose signature has `using (..., x: &R, ...)`, the compiler looks up the innermost active capability binding for requirement `R` in scope (either from an enclosing `provide` block or from the caller's own `using` clause) and passes it implicitly.
   - A `^R` capability in scope may be implicitly reborrowed as `&R` when a callee only needs `&R` (just like `mut` → `ref` reborrowing), or reborrowed as `^R` for a callee needing `^R`.
   - If no active capability for `R` is in scope, compilation fails with a diagnostic naming `callee` and the missing requirement `R` (suggesting either adding `using (...: &R)` to the caller or wrapping the call in `provide (... as R) { ... }`).
3. **Nested `provide` shadowing:** An inner `provide (&mock as Clock) { ... }` shadows an outer `Clock` binding for its lexical block only; when the inner block exits, the outer binding is active again.
4. **Private vs `pub` boundaries:**
   - `pub fn` and `pub` methods must declare `using (...)` explicitly.
   - Private `fn`s may omit `using (...)` and have their required capabilities inferred in Step 4, or declare them explicitly.
   - `.sci` interfaces record the `using (...)` list of every `pub` function so separate compilation checks call sites without reading source files.

### 4.2 Borrow Checking and Lifetimes
- `provide (&x as R)` creates a normal `Shared` loan on `x`; `provide (^x as R)` creates a normal `Mut` loan on `x`.
- Both loans are governed by NLL and end when the `provide` block exits (or earlier after the last capability use).
- While `provide (^buf as Logger) { ... }` is active, accessing `buf` directly inside the block is rejected with **E001** (standard exclusive-borrow conflict).
- No `'static` bound or heap allocation is required.

### 4.3 Structured Concurrency (`scope`, `start`, `spawn`)
- A task launched via `start` or `spawn` inside a `provide` or `using` scope may call functions requiring `using (c: &R + Sync)` (shared across tasks for the `scope`'s lifetime `s`) or `using (c: ^R + Send)` (captured by at most one task).
- If the active capability lacks `Sync` (for shared capture) or `Send` (for exclusive capture), the compiler rejects the task launch with **E304** — identical to ordinary scoped borrows in `spec/concurrency.md` §3.
- No thread-local storage (TLS) is used; capabilities pass directly into the task's capture struct.

### 4.4 Closures, Function Pointers, and Proofs
- **Function pointers:** A `fn` with a non-empty `using (...)` clause has extra ABI parameters and cannot be passed directly where a plain C function pointer `(A) -> R` is expected (**E016**). Wrap it in a stack closure `(x) use [&clk] => ...` instead.
- **Closures:** A closure body inside a `provide`/`using` scope captures capabilities explicitly in `use [...]` (or via implicit capability forwarding if the closure itself has no `extern "C"` constraint — see §7).
- **Proofs and contracts:** A function with a non-empty `using (...)` clause is not proof-pure (**E503**) or contract-pure (**E513**), because `dyn_ref`/`dyn_mut` dispatch is opaque to the normaliser (`spec/rules.md` C.5). `judge` requires zero changes.

---

## 5. C99 Lowering

`using` and `provide` erase completely into ordinary C99 parameters:

```safec
fn record_event(name: str) -> void using (clk: &Clock, log: ^Logger)
```

lowers to:

```c
void sc_unit_record_event(sc_str name, sc_dyn_ref clk, sc_dyn_mut log);
```

- Zero runtime service registry.
- Zero thread-local storage.
- Zero heap allocation.
- Works identically on freestanding Tier 1 embedded targets (`--freestanding --os-binding=none`).

---

## 6. Non-Goals

- **No resumable algebraic effects or delimited continuations** (preserves flat C99 stacks and deterministic `Drop`/`defer`).
- **No monadic `Effect<A, E, R>` wrapper type or `yield*` syntax** (preserves zero function colouring).
- **No dynamic / runtime service container** (every capability is resolved statically at compile time).
- **No changes to `satisfy` coherence (`E506`) or orphan rules (`E507`).**

---

## 7. Open Questions

1. **Static (monomorphised) capability dispatch:** Should `using` also support a monomorphised form `using (C: Clock)` (zero vtable overhead in hot loops) alongside `dyn_ref`/`dyn_mut`, or keep v1 strictly fat-pointer `dyn_ref`/`dyn_mut` to avoid monomorphisation bloat?
2. **Multiple instances of the same requirement:** Matching by requirement type `R` means at most one active `Logger` per scope. Is requiring distinct newtype/marker requirements (`AuditLogger`, `DebugLogger`) or explicit parameters sufficient, or should `provide` support named slots?
3. **Closure capture ergonomics:** Inside a `provide (&clk as Clock) { ... }` block, should a stack closure `(x) => record_event(x)` be required to list the capability in `use [...]`, or borrow active capabilities automatically when non-escaping?
4. **Proposed diagnostic codes:** Allocate codes in the E3xx range for: missing capability in scope at call site, duplicate requirement in one `using` or `provide` list, and non-object-safe requirement in `using`.
