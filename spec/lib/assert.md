# std/assert: run-time assertions that trap

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding; compile-time macros that expand to the prelude builtin `trap`)
Anchor: none (`trap` and `unreachable` are prelude builtins: `spec/language.md` §13.1, §14.4, Q133; this module only builds on them)
Depends on: `std/target` (`DEBUG`, declared in `target.md` §3; L-assert-3 resolved); otherwise only the prelude `trap` and, for the condition text, `std/meta` (`text_of`, Q153)
Replaces: `<assert.h>` (`assert`, `NDEBUG`)

## Purpose and scope

`std/assert` provides checks that a program makes about its own state while it runs: `assert(cond)` ends the program with a trap when `cond` is false. They are for conditions that depend on run-time values and that the checker cannot prove; they are **not** contracts and **not** laws:

| Facility | When it is evaluated | Visible to the checker | Use |
|---|---|---|---|
| `requires(e)` on a function | at every call, statically discharged when provable, else a run-time trap (`spec/rules.md` B.4, C.3a) | yes: part of the signature, shown in the proof report | a precondition callers must meet |
| `law` / `ensures` | by proof or test, never at run time (`spec/rules.md` B.2) | yes | a property of the code |
| `assert(e)` (this module) | at run time, on the path where it is written | only as a branch condition (below) | a check inside a body |
| `debug_assert(e)` | at run time in builds with debug assertions only | likewise | an expensive check |
| `unreachable()` (prelude) | at run time, always traps | as a diverging call | a path that cannot run |

Everything here is a trap (`spec/language.md` §14.4), so a failing assertion ends the program, runs no `defer` or `Drop`, and cannot be caught. A recoverable condition is a `Result`, not an assertion.

**Relationship to `std/test` (consistency pass; settles L-test-6).** The two modules answer different questions and are meant to be used together:

| | `std/assert` (this file) | `std/test` (`test.md`) |
|---|---|---|
| Used in | production code and test code | bodies of `test "name" { ... }` items, and helpers they call |
| Failure | `trap` (ends the process, no recovery, fixed message) | `expect*` record (file, line, message) in the test's record and return a `bool`; the body goes on and the test is reported failed at its end (no `longjmp`, Q158); `require*` record, then trap |
| Message | a fixed `str(static)`; no values | formats the compared values with `std/fmt` |
| Names | `assert`, `assert_msg`, `assert_eq`, `assert_ne`, `debug_assert*` | `expect`, `expect_eq`, `expect_ne`, `expect_str_eq`, `expect_bytes_eq`, `expect_near`, `expect_none`, `require*`, `fail`, `skip` |
| Tier | 1 | 3 |

The names are disjoint on purpose, so both modules may be included unqualified in one unit with no clash (E203). An `assert*` that fails inside a test body is a trap, which fails only that test under `safec test`'s default per-test process isolation (it ends the whole run under `--no-isolate` or without process support) and is reported by the runner with the trap message and location; use `expect*` in tests to get a recorded, non-fatal failure with the values shown. Production code never imports `std/test`. A test that wants to check that a precondition traps relies on isolation (a trap cannot be caught).

Not here: test assertions with failure reports and a test runner (`std/test`, Tier 3); `static_assert` (`std/meta`, compile time); `assume`-style optimiser hints (SafeC has none, Q133: a check is never assumed true); printing of values (a trap message is a fixed string, L-assert-5).

**`unreachable` and `trap` are not declared here.** They are prelude builtins (`spec/language.md` §13.1, Q133), always in scope, and the prelude names may not be redeclared (§13.1, "Builtin and prelude names"). `spec/stdlib.md` §2 nevertheless lists `unreachable` among the key contents of `std/assert`; see L-assert-1.

## Import

```
use a = include("std/assert.sc");
```

The macros are called qualified, `a.assert(x > 0);`, like any `fn @` of an imported module. An unqualified `include("std/assert.sc");` (the form without `use`) brings the same names into scope unqualified, so `assert(x > 0);` works (`spec/language.md` §3.3).

## Types

None. The module declares one constant:

```
pub const DEBUG_ASSERTIONS: bool = target.DEBUG;   // target = include("std/target.sc"); `DEBUG` is declared in target.md §3
```

`true` in a debug build and `false` in a release build. A `bool` constant: `Copy`, `Send`, `Sync`.

## Requirements

None declared. `assert_eq` and `assert_ne` use the built-in `==` and `!=` of the operand type (`spec/language.md` §7.1), which on a type parameter resolves through the prelude requirement `PartialEq(T)` (`spec/generics.md` §4); no satisfaction is provided or required beyond that.

## Why macros, and how they behave

Each operation is a compile-time function (`fn @`, `spec/language.md` §3.5) that returns a statement, not an ordinary function, for three reasons:
1. A function call would report the trap at the line of the `trap(...)` inside the library. A macro expansion places the `trap` at the call site, so the diagnostic of §14.4 (`file:line:col: trap: explicit: message`) names the line of the failing assertion (L-assert-2).
2. Arguments are syntax, so `debug_assert` can leave its condition unevaluated when disabled, and `assert_eq` can evaluate each operand exactly once.
3. `trap` needs a `str(static)`; the macro passes literals through without a run-time string.

A call is a statement: `assert(cond);`. Used in an expression position it is E310 (a statement where an expression is required). The condition has type `bool` (E300 otherwise). Hygiene: the expansion's temporaries cannot capture or shadow call-site names (`spec/language.md` §3.5).

## Functions (macros)

```
pub fn @assert(cond: expr) -> stmt
pub fn @assert_msg(cond: expr, msg: expr) -> stmt
pub fn @assert_eq(left: expr, right: expr) -> stmt
pub fn @assert_ne(left: expr, right: expr) -> stmt
pub fn @debug_assert(cond: expr) -> stmt
pub fn @debug_assert_msg(cond: expr, msg: expr) -> stmt
pub fn @debug_assert_eq(left: expr, right: expr) -> stmt
pub fn @debug_assert_ne(left: expr, right: expr) -> stmt
```

- **`assert(cond)`** expands to
  ```
  if !(cond) { trap("assertion failed"); }
  ```
  `cond` is evaluated exactly once, in all build modes. On a false condition the program traps with kind `explicit` and the message `assertion failed`. Complexity: that of `cond` plus one branch. No allocation.
- **`assert_msg(cond, msg)`**: the same with `trap(msg)`. `msg` must be a `str(static)` (a string literal or a static `const`; E300 otherwise). The message is shown verbatim: `explicit: <msg>`.
- **`assert_eq(left, right)`** expands to
  ```
  {
      const _l = left;
      const _r = right;
      if !(_l == _r) { trap("assertion failed: left == right"); }
  }
  ```
  `left` then `right` are each evaluated exactly once, in that order (`spec/language.md` §7.5), and moved or copied into hygienic temporaries. `==` must be defined for their common type: integers, floats (IEEE: `assert_eq` of two NaNs fails), `bool`, `char`, plain enums, `ptr(T)`, `str`, slices, arrays, tuples, `Option`, `Result`, `String`, `Vec(T)` and any type with a `PartialEq` satisfaction (content equality, Q140), or an abstract `T` under `where PartialEq(T)`; for a struct or payload enum without a `PartialEq` satisfaction the expansion is E300. The comparison `_l == _r` borrows the temporaries (`equals(&_l, &_r)`, `spec/language.md` §7.1), so operands of a move-only type are bound by value, compared through borrows and dropped at the end of the block.
- **`assert_ne(left, right)`**: `!(_l != _r)` i.e. traps when `_l == _r`, message `assertion failed: left != right`; same operand rules.
- **`debug_assert*`**: the same checks, guarded by the constant:
  ```
  if DEBUG_ASSERTIONS { <the expansion of the matching assert> }
  ```
  When `DEBUG_ASSERTIONS` is `false` the operands are **not evaluated** (as with C `assert` under `NDEBUG`), so they must not carry effects the program relies on. They are still parsed, type-checked and borrow-checked, so a release build cannot silently stop compiling the check (the `if` is on a constant, which the C compiler removes). No other effect on the build.
- Messages are `str(static)` strings: the macros cannot embed operand values (`trap` takes only `str(static)`, L-assert-5). The condition's source text is available as `meta.text_of(cond)` (Q153, L-assert-2), a `str(static)` that a macro can pass as the message.

### Interaction with the checker

An `assert` expands to an `if` whose branch diverges (`trap` is a diverging call, `spec/language.md` §8.2, Q133; the borrow checker treats it as an exit edge without drops). The C.3a fall-through rule of `spec/rules.md` (after `if c { ...return }`, the rest has the fact `c` false) is stated there for paths ending in `return`; if a diverging `trap` is treated alike, `assert(i < n);` makes `i < n` a fact for a later `requires` discharge, and an `assert(false)`-like condition that is provably false is reported statically like any dead check. This is a request, not a given: L-assert-4. Until it is settled, nothing in the checker depends on an assertion.

A failing assertion is reported by the trap routine of §14.4: one line to standard error with `fputs` and `abort()`; no allocation is needed, which is why assertions are usable in freestanding code.

## Errors

None: the module has no error type and no function returns a `Result`; a failing check traps (§14.4). Diagnostics raised by misuse: E300 (`cond` is not `bool`; `msg` is not `str(static)`; operands of different types or without `==`), E310 (a macro call in expression position), E512 (`assert_eq` in a generic body on a `T` without a `PartialEq(T)` constraint: the `==` is not allowed there), E505 (an instantiation of such a body whose `T` has no satisfaction), E603 (the build constant read in compile-time code that needs an evaluation it cannot make).

## Safety

All macros are safe and expand to safe code (their tokens carry the macro's own safety context; operands carry the call site's, `spec/language.md` §3.5, Q58). A caller's operand that needs `unsafe` (a raw-pointer dereference) is allowed only when the call is already inside `unsafe`. No `unsafe` surface of the module, no `unsafe satisfy`.

## C lowering and platform

The expansion is ordinary SafeC, so it lowers like any `if` and `trap` (§14.4): a test, a call to the trap routine with the file, line, column and message, and `abort()`. `DEBUG_ASSERTIONS` is a `static const` folded by the C compiler. Cost when passing: one compare-and-branch. Freestanding targets: the trap routine's use of `fputs` and `abort` is the one dependency, as for every trap; a freestanding build may substitute its own trap handler (`spec/language.md` §14.4 leaves the routine to the implementation).

## Examples

```
use a = include("std/assert.sc");

fn bucket(i: usize, n: usize) -> usize {
    a.assert_msg(n > 0, "bucket count must be positive");
    a.debug_assert(i < 1000000);                 // evaluated only in debug builds
    return i % n;
}

fn parity(x: u32) -> u32 {
    const p = x & 1;
    a.assert_eq(p * 2 + (x & 1), 3 * p);          // operands evaluated once, left then right
    match p {
        0 => { return 0; }
        1 => { return 1; }
        default => { unreachable(); }             // prelude builtin, not from std/assert
    }
}
```

## Open questions

- **L-assert-1** (conflict, `spec/stdlib.md` §2). The `std/assert` row lists `unreachable` among "key contents". It is a prelude builtin (`spec/language.md` §13.1, Q133) and cannot be redeclared (prelude names), so the module neither provides nor re-exports it. Recommendation: edit the `stdlib.md` row to `assert`, `assert_msg`, `assert_eq`, `assert_ne` and the `debug_` forms, with a note "`unreachable` and `trap`: prelude".
- **L-assert-2.** **Resolved (Q153):** (a) `file()`, `line()` and `meta.column()` in a spliced quote, and the position of a `trap` it expands to, denote the outermost call in run-time code of the expansion, i.e. the assertion's call site (`spec/language.md` §3.5); (b) `meta.text_of(e: token) -> str(static)` returns the source text of the condition (comments removed, whitespace runs collapsed), so a message can name the failing condition.
- **L-assert-3.** Resolved in consistency pass: option (a) was adopted, `target.DEBUG` is declared in `target.md` §3 (`bool`, default `true`, `--release` makes it `false`, stated in the build report). Original question: there is no standard debug/release switch: `std/target` listed `ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `HAS_GC`, `HAS_THREADS` only. Options: (a) add `target.DEBUG` (a `bool` set by a compiler flag, default `true`, off with `--release`); (b) a separate `pragma`; (c) none (assertions always on). Recommendation: (a), with the report stating `debug assertions disabled` like `--f-disable-boundscheck` (`spec/language.md` §15.3), since a release build changes which checks run.
- **L-assert-4.** Whether a branch that ends in `trap(...)` or `unreachable()` contributes the negated condition as a fact after the `if` (`spec/rules.md` C.3 states the fall-through rule for `return` only). Recommendation: extend the rule to every diverging call (Q133); it makes `assert` a lightweight way to discharge `requires`.
- **L-assert-5.** A trap message is `str(static)`, so no value can be printed on failure. `assert_eq` is much less useful without "left: 3, right: 4". Options: (a) leave to `std/test` (Tier 3, hosted, can allocate and print before trapping); (b) a freestanding "failure hook" `fmt`-based sink that the trap routine calls, in `std/fmt` Tier 1; (c) allow `trap` a formatted message from a stack buffer. Recommendation: (a) now, (b) later, with the hook defined in `spec/language.md` §14.4.
- **L-assert-6.** **Resolved (Q140):** `str`, slices, arrays, tuples, `Option`/`Result`, `String` and `Vec(T)` have content `PartialEq` through borrowed operands, so `assert_eq(name, "x")` on text works as written; structs without a satisfaction remain E300.
