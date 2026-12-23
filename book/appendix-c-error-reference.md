# Appendix C. Compiler Error Reference

Craft diagnostic codes follow the pattern `E` plus three digits, partitioned into seven fixed ranges (`spec/language.md` §15.2). Warnings reuse the code of the rule they report; lints have names rather than codes (`implicit_drop`, `unreachable_code`, `unused_scope_result`, `unwaited_child`).

## C.1 Ownership and Borrows (`E001`–`E099`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E001** | Conflicting access while a borrow is live | Finish using the existing `&`/`^` borrow before mutating or borrowing exclusively |
| **E002** | Use of moved/freed value, or partial move out of field/index/deref | Pass a borrow instead of moving, or use `swap`/`replace`/`take` |
| **E003** | Write or `self: ^T` call through `&T`, `const own(T)`, `dyn_ref`, or `ptr const T` | Declare the binding `var` and take `^x` instead of `&x` |
| **E010** | Missing or ambiguous lifetime on a returned borrow | Add `a: lifetime` and tie the return type to the input borrow |
| **E011** | Arena borrow used after arena was dropped | Keep the `Arena` alive past the last use of its borrows |
| **E012** | `free` called on a `gc` or non-`own` value | Only call `free` on `own(T)` |
| **E013** | Owner inside `gc(T)` or `gc` inside untraced storage (e.g. `Arena`) | Keep owners outside `gc(T)` and `gc(T)` outside `Arena` |
| **E014** | Stack closure outlives captured borrow, or `own`/`gc` closure captures a borrow | Move owned values into escaping closures |
| **E015** | Element borrow held across container growth/rehashing (`Vec.push`, `Map.insert`) | End the element borrow before mutating the container |
| **E016** | Capturing closure passed where plain function pointer `(A) -> R` is expected | Accept `&((A) -> R)` / `^((A) -> R)` or remove captures |
| **E017** | Borrow outlives its source local or dropped value | Return an owned value instead of a borrow of a local |
| **E018** | Outer variable missing from `use [...]` or invalid capture mode | List every captured variable explicitly with `&x` or `^x` |
| **E019** | `diverges` function has a reachable `return` or fall-through exit | Loop infinitely or terminate via `trap`/`exit` |

## C.2 Lexical and Syntax (`E100`–`E199`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E100** | Invalid character, escape, or unterminated literal/comment | Fix the token or escape sequence |
| **E101** | Suffix directly after numeric literal (e.g. `42u`) | Write `42 as u32` or annotate the binding |
| **E102** | Duration literal overflows `u64` milliseconds | Use a smaller duration |
| **E103** | `$` used outside `quote { ... }` | Only splice inside `quote` |
| **E104** | Unbalanced delimiters in `quote` or untaken `when` branch | Balance `()`, `[]`, `{}` |
| **E105** | Unparenthesized struct literal in `if`/`while`/`match` condition | Wrap in parentheses: `if x == (Point { x: 0, y: 0 }) { ... }` |
| **E106** | Chained comparison (`a < b < c`) or chained `or` | Write `a < b && b < c` or parenthesize `or` |
| **E107** | Assignment used as expression or chained (`a = b = 1`) | Make assignment a standalone statement |
| **E108** | Mixed bitwise operators without parentheses (`a \| b & c`) | Add explicit parentheses: `a \| (b & c)` |
| **E109** | retired (formerly `switch` keyword); no longer emitted | `switch` is an ordinary identifier; use `match` |
| **E110** | C preprocessor directive (`#include`, `#define`, `#if`) | Use `include`, `const`, `when`, or `macro` |
| **E111** | Empty tuple `()` or 1-element tuple `(T,)` | Use `void` or plain `T` |
| **E112** | Misplaced `comptime`/`macro`/`theorem` head or wrong return domain | Use `theorem` for `prop` results, `macro`/`comptime fn` at item start |
| **E113** | Reserved or foreign keyword (`let`, `impl`, `trait`, `case`, `do`) | Use the Craft spelling (`const`/`var`, `satisfy`, `requirement`, `match`) |
| **E114** | General grammar error | Check syntax against the expected construct |
| **E115** | Unterminated raw string `r#"..."#` | Match the closing `"` with the same number of `#` |
| **E116** | Body-less intrinsic declaration or `macro` outside compiler-provided unit | Supply a body (or write `comptime fn` in a compiler-provided unit) |
| **E117** | Rest parameter `...C` not last or outside `comptime fn`/`macro` | Place `...C` last on a `comptime fn` or `macro` |

## C.3 Names, Modules, and Pragmas (`E200`–`E299`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E200** | Unresolved name, or `p.f` / `p.m()` on a raw `ptr(T)` | Check spelling/imports, or write `(*p).f` inside `unsafe` |
| **E201** | Duplicate declaration or shadowing an enclosing block name | Choose a distinct variable name |
| **E202** | Circular `include` dependency | Break the cycle by extracting shared types into a third unit |
| **E203** | Ambiguous unqualified imported name | Import with `use alias = include(...);` |
| **E204** | Access to private item or private struct field from another unit | Mark the item/field `pub` or expose a method |
| **E205**–**E208** | Misplaced, inapplicable, duplicate, or unknown `pragma(...)` | Put file pragmas first and item pragmas directly above the target item |
| **E209** | User item reuses a prelude name | Rename the item (or use `use c = cinclude(...)` for C names like `free`) |
| **E210** | Same name defined as both runtime `fn` and `comptime fn`/`macro` | Use distinct names |
| **E211**–**E213** | Duplicate, non-string-literal, or non-top-level `test` item | Give each top-level `test "name" { ... }` a unique string literal |
| **E214** | Use of GC, `Dyn`, or binding-backed item whose binding/capability is disabled | Pass `--gc-binding=...`, `--os-binding=...`, or select a target preset with the capability |

## C.4 Types, Inference, Patterns, and Concurrency (`E300`–`E399`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E300** | Type mismatch | Convert explicitly with `as` or fix the expression type |
| **E301** | Uninitialized declaration/field whose type is not `Zeroable` | Provide an explicit initializer |
| **E302** / **E303** | Non-exhaustive `match` (error) / redundant `default` (warning) | Add missing variants or `default` (or remove redundant `default`) |
| **E304** | Non-`Send` value moved into/out of task, or non-`Sync` value shared across tasks | Use `Arc`/`Mutex`/`Atomic` or keep non-`Send` types on one task |
| **E305** / **E311** | Inference cannot guess ownership mode / unconstrained type | Add an explicit type annotation |
| **E306** | Slice range or `raw_ptr` applied to a non-place rvalue | Bind the array/value to a local variable first |
| **E308** / **E309** | Wrong argument kind (type vs value) / partial generic argument list | Pass either all compile-time args or none |
| **E313** / **E314** | Integer literal out of range / disallowed `as` cast (e.g. `int as bool`) | Widen target type or write `x != 0` |
| **E316** | Blocking `select` missing a `cancelled` arm (or invalid arm) | Add `cancelled => { ... }` |
| **E317** | `start` tasks in one `scope` have differing `Result` error types | Unify error types or use `spawn` |
| **E318** | Invalid `atomic.Ordering` for the atomic operation | Use a valid ordering (e.g. `Acquire`/`Relaxed`/`SeqCst` on `load`) |
| **E319** | `void` used as value/variable/element/pointee type | Use `ptr u8` for untyped memory or remove the binding |
| **E320** | Arena allocation of a type needing `Drop` | Allocate only non-`Drop` types in an `Arena` |
| **E321** | Type satisfying `Deref` declares a `self` method | Make the operation a qualified associated function |
| **E322** | `match` on external `pragma(non_exhaustive)` enum without `default` | Add a `default` arm |
| **E326**–**E329** | Invalid enum underlying type or discriminant | Use a fixed-width/C-ABI integer type and unique constant discriminants |
| **E332** | Unused lifetime parameter on a type | Remove it or wrap with `Held(a, T)` |

## C.5 `unsafe`, FFI, and Build (`E400`–`E499`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E400** / **E401** | Unsafe operation / `var` global access outside `unsafe` | Wrap in `unsafe { ... }` (or use `Atomic`/`Mutex` for globals) |
| **E402** | Conflicting foreign declaration or reserved `extern "C"` export name | Match the C header prototype; avoid C keywords and `sc_` prefix |
| **E403** | `goto` outside `unsafe` or crossing an owner/`defer` boundary | Use labelled `break`/`continue` instead |
| **E404**–**E406** | Stale `.crafti`, C compiler rejection, or link/ABI/config mismatch | Rebuild all units under one target configuration |
| **E407** | Invalid `setjmp` position or function has owners/`defer` | Restrict `setjmp` to condition of `if`/`match`/`while` in an owner-free function |
| **E408** | Compile-time `sizeof`/`alignof`/`offset_of` disagrees with C compiler | Fix target `.target` layout model to match the C toolchain |
| **E409** | Refused IEEE-breaking C flag (`-ffast-math`, `-Ofast`, `/fp:fast`) | Remove the flag; use unit-level `pragma(fp(contract));` if needed |
| **E410** | Feature/pragma unsupported on selected target or C compiler family | Guard with `when (...)` or choose a supported target |

## C.6 Laws, Contracts, Proofs, and Generics (`E500`–`E599`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E500**–**E502** | Proof rejected / term has no normal form / neutral type mismatch | Mirror the function's `match`/`if`, add facts, or use `rewrite` |
| **E503** / **E513** | Proof or contract uses impure/unsafe/mutating operations | Extract a pure helper function and prove/specify the helper |
| **E504** | Recursive proof fails structural termination check | Recurse on `n - 1` under `n != 0`, `s[1..]`, or add `decreases(e)` |
| **E505**–**E508** | Missing, duplicate/overlapping, orphan, or invalid `satisfy` | Satisfy the requirement in the requirement's or type's unit |
| **E509** | Independent `judge` rejected a certificate accepted by the compiler | Report as a compiler bug |
| **E510** | `old(x)` used outside `ensures` or on non-`mut` parameter | Only use `old(x)` inside `ensures` for `Copy` `mut` parameters |
| **E512** | Generic body uses an operation not granted by `where` | Add the required bound (e.g. `where Copy(T)`) |
| **E514** | Obligation below `--require` gate level or `open` | Replace `todo()`, add proof/test, or adjust `--require` |
| **E515** | `theorem` has both a body and a non-`proof` `by mode` | Remove `by mode` when providing a proof body |

## C.7 Compile-Time Evaluation (`E600`–`E699`)

| Code | Meaning | Typical Fix |
|---|---|---|
| **E600** | Compile-time fuel exhausted | Simplify compile-time loop or increase `--fuel` |
| **E601** | `error("msg")` or `meta.static_assert` failed | Fix the violated compile-time condition |
| **E602** | `when` condition is not a compile-time `bool` | Ensure condition evaluates to `bool` at compile time |
| **E603** | Floating-point value in compile-time code | Use integer arithmetic at compile time |
| **E604** / **E605** | Invalid `$splice` name or wrong syntax category in `quote`/`meta.parse` | Splice only parameters/compile-time `const`s of matching syntax category |
| **E606** | Cycle between compile-time expansion and type checking | Reorder declarations so reflected types appear above macros |
| **E607** | Reflection misuse (`fields_of` on non-struct, undeclared type, bad `ident`) | Check `meta.kind_of(T)` first and declare `T` above the call |
| **E608** / **E609** | Compile-time-only type used at runtime / `sizeof(T)` on type param at comptime | Keep `type`/`token`/`prop` compile-time-only; compute `sizeof` on concrete types |
| **E610**–**E613** | `meta.embed` file missing, outside sandbox roots, non-regular, or too large | Check path, add `--embed-allow=DIR`, or raise `--embed-max` |
| **E614** / **E616** / **E617** | `meta.parse` syntax error / `meta.eval` depth limit / expansion node budget | Fix generated syntax or adjust `--ct-eval-depth` / `--ct-nodes` |

---
[← Appendix B. Standard Library Tour](appendix-b-stdlib-tour.md) | [Index](index.md)
