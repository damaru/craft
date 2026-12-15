# Proposal: `typeof(expr)` as a Type

Status: **Adopted and applied (Q199), 2026-12-07**
Amends: `spec/language.md` §1.4 (contextual words), §4.2 (type forms), §2.2 (processing order); `spec/grammar.md` §2.2 (`type`); `spec/type-inference.md` §2; `spec/lib/meta.md` §1 ("reflect on values or expressions: not provided").
Source: C23 `typeof` (N2927), GCC `__typeof__`, C++ `decltype`.

## Problem

SafeC infers the types of locals (`const x = e;`), of private-function parameters and results, and of generic arguments. It has no way to *name* the type of an expression where inference does not reach:

| Position | Today |
|---|---|
| a `pub fn` signature (explicit types are required, `type-inference.md` §2) | the type must be written out, even when it is "the type of this parameter's field" |
| a struct or enum field (always explicit) | same |
| a generic result that follows from an operation, `-> typeof(a * b)` | no way to say it |
| generated code in a `comptime fn` macro: `var tmp: ??? = $e;` | `const tmp = $e;` works, but a *declaration* generated for another item cannot |
| a type that depends on a C name: the type of a `cinclude`d global or field | it must be spelled out and kept in sync by hand |

`std/meta` cannot help: it "does not reflect on values or expressions" (`meta.md` §1) and `fields_of` needs the type of the struct, not of an expression.

How much this matters today is limited, and the proposal says so (see "Value"). It becomes important if operator requirements ever get an output type (`Mul(A, B)` with `C = A * B`, the NumPy/PyTorch case); the operator table in `generics.md` §4 is single-parameter (`Add(T)`: `add(T, T) -> T`), so `typeof(a * b)` is `T` today.

## Design

Two different features hide behind the word. They have different costs, so they are separated.

### Form 1: `typeof(e)` in type position (proposed now)

```
fn norm2(a: ref(Vec3)) -> typeof(a.x) { ... }        // the type of the field
struct Cache { key: u64, hash: typeof(hash_of(0)) }  // follows a function's result type
const total: typeof(a + b) = a + b;
```

Rules:
1. **Syntax.** `type = ... | "typeof" "(" expr ")"`. `typeof` is a *contextual* word, recognised only immediately before `(` in a type position (the mechanism of `exists` and `forall`, language §1.4, Q151). It is not a reserved word, so no existing identifier breaks. `typeof(T)` with `T` a type is an error (E3xx): the operand is a value expression.
2. **Not evaluated.** The operand is type-checked and *never run*: no side effects, no moves, no loans, no counts as a use for the borrow checker, no run-time code. A moved-from or not-yet-initialised variable may be named. (C's one exception, variable-length arrays, does not exist in SafeC.)
3. **Where it is resolved.** In **Step 4**, with the obligation engine (`type-inference.md` §3): `typeof(e)` is replaced by the inferred type of `e`, as if the author had written it. After that point it is an ordinary type; equality, requirements and monomorphisation see no trace of it. Generic code: `typeof(x)` with `x: T` is `T`; `typeof(a + b)` with `Add(T)` is `T`. Monomorphisation substitutes.
4. **No decay, no hidden modes.** The result is exactly the type of `e`, including its ownership and access constructor (`ref`, `mut`, `own`, `slice`, `str`). This respects design rule 2 and Q100: nothing is inferred that the source does not already state, because the operand states it (`&a`, `^a`, `box(...)`).
5. **Lifetimes.** A lifetime in the resulting type cannot be named, so each one becomes a fresh elided region. `typeof(&a)` is therefore usable where holes are (locals, private-function signatures, `type-inference.md` §2) and is an error in a `pub` signature or a field when the result mentions a lifetime (E3xx: "lifetime of `typeof` not nameable here; write the type"). `typeof` of an owned or plain value type is allowed everywhere.
6. **Dependency order.** The operand may name only items, parameters and locals that are already in scope and typed (declared earlier, or items checked on demand, language Q118). A cycle (`struct A { f: typeof(g()) }` where `g`'s inferred result uses `A`) is an error (E3xx: circular type).
7. **Not a term under G.5.** The operand does not become a value dependency of the type: only its type is used. `typeof` adds no arithmetic or normalisation to the trusted core (`rules.md` G.5.5).
8. **Public signatures and separate compilation.** A `pub` signature containing `typeof(...)` is recorded in the unit's interface in resolved form, so importers never see the operand (`spec/language.md` §2.1, interface text format).

**C99 lowering.** Nothing. C99 has no `typeof`, and none is needed: the compiler substitutes the resolved type before lowering (rule 5).

### Form 2: `meta.type_of(e: expr) -> type` for compile-time code (not proposed now)

A `comptime fn` that wants the type of an argument *while it runs* needs Step 4 to type that expression during Step 3. The language already runs the two steps on demand (Q118), and `eval(e)` types an expression at expansion. But there is a real obstacle: local inference is bidirectional and uses *later* statements (`type-inference.md` §2: "from `e` and from subsequent uses"), so the type of a local may not be settled when the macro runs. Rules would have to say "the type must be determined by what precedes the call", and a failure mode (E607-style "not yet known") exists in `meta.md` already for items. That is a larger design than Form 1.

Macros do not need Form 2 for the common case: a macro **emits** `typeof($e)` into the code it generates, and Form 1 resolves it in Step 4. Only a macro that must *branch* on the type of an argument needs Form 2. Deferred; recorded here so the two are not confused.

## Value

| Use | Value of Form 1 |
|---|---|
| `pub fn` and field types that track another type | medium: removes duplicated type spellings, keeps them in sync under refactoring |
| macro-generated declarations (`derive`-like) | medium: `typeof($e)` in a quote |
| FFI: the type of a C global, field or macro result | medium: avoids hand-copied `c_int` / `c_long` choices |
| generic results of operations | low now (operators are single-parameter), **high** if mixed-type operators (`Mul(A, B)`) are added |
| local bindings | none (`const x = e;` already infers) |

## Design choices

- **Choice A (recommended): Form 1 only.** Small, resolved in an existing step, no new trusted-core work, no change to `std/meta`.
- **Choice B: Form 1 and Form 2.** Requires specifying "typed at expansion" for locals. Defer until a macro needs it.
- **Choice C: do nothing.** Acceptable while operators are single-parameter. Cost: signatures drift from their dependencies, and a future mixed-type operator design has no way to name its result in a signature without an associated-type feature.
- **Alternative: associated types on requirements** (`type Output;`). A more general answer for operator results and iterators, and independent of this proposal; it does not name the type of an arbitrary expression. If associated types are added, `typeof` stays useful for fields and FFI.

## Errors

New codes in the E3xx type range (numbers left to the diagnostics table): `typeof` applied to a type; lifetime not nameable in a `pub`/field position; circular `typeof`; operand does not type-check (the operand's own error is reported, not a second one).

## Open questions

- Is `typeof(e)` allowed in a requirement's signature (`rules.md` B.x)? Proposed yes when the operand names only the signature's own parameters; this is what would give a poor-man's associated type.
- Should the interface print the resolved type or keep `typeof` for readability in `safec doc`? Proposed: resolved in the interface, original text in documentation.
- Should `typeof` also accept a *place* with a loan in flight (`typeof(^x)`)? Proposed yes; it creates no loan (§2 above).

## Acceptance

- `fn f(p: ref(Point)) -> typeof(p.x)` with `x: f32` returns `f32`; `p` is not moved or borrowed by the signature.
- `struct S { a: i32, b: typeof(zero_i32()) }` is accepted when `zero_i32() -> i32`; a field cannot name a sibling field (there is no `self` in a declaration), so `typeof(a)` there is an unresolved name.
- `-> typeof(&x)` in a `pub fn` is the lifetime error; the same in a private `fn` is accepted.
- `typeof(a + b)` in a generic with `Add(T)` is `T`, and after monomorphisation the C output contains no trace of `typeof`.
- A `comptime fn` that emits `var tmp: typeof($e) = $e;` expands, and a mismatch (wrong `$e` type) is reported at the macro's call site (§3.5).
