# std/assert: run-time assertions that trap

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding; compile-time macros that expand to the prelude builtin `trap`)
Anchor: none (`trap` and `unreachable` are prelude builtins: `spec/language.md` §13.1, §14.4, Q133; this module only builds on them)
Depends on: `std/target` (`DEBUG`, declared in `target.md` §3; L-assert-3 resolved); `std/fmt` and `std/rw` (`SliceWriter`) (the failure report of `assert_eq` and `assert_ne`, Q160, Q171); otherwise only the prelude `trap` and, for the condition text and `Location`, `std/meta` (`text_of`, Q153)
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
| Message | a fixed `str(static)`; `assert_eq`/`assert_ne` also print both values (Q160) | formats the compared values with `std/fmt` |
| Names | `assert`, `assert_msg`, `assert_eq`, `assert_ne`, `debug_assert*` | `expect`, `expect_eq`, `expect_ne`, `expect_str_eq`, `expect_bytes_eq`, `expect_near`, `expect_none`, `require*`, `fail`, `skip` |
| Tier | 1 | 2 |

The names are disjoint on purpose, so both modules may be included unqualified in one unit with no clash (E203). An `assert*` that fails inside a test body is a trap, which fails only that test under `safec test`'s default per-test process isolation (it ends the whole run under `--no-isolate` or without process support) and is reported by the runner with the trap message and location; use `expect*` in tests to get a recorded, non-fatal failure with the values shown. Production code never imports `std/test`. A test that wants to check that a precondition traps relies on isolation (a trap cannot be caught).

Not here: test assertions with failure reports and a test runner (`std/test`, Tier 2); `static_assert` (`std/meta`, compile time); `assume`-style optimiser hints (SafeC has none, Q133: a check is never assumed true); general printing of values (only the failure report of `assert_eq`/`assert_ne` formats values, L-assert-5).

**`unreachable` and `trap` are not declared here.** They are prelude builtins (`spec/language.md` §13.1, Q133), always in scope, and the prelude names may not be redeclared (§13.1, "Builtin and prelude names"). `spec/stdlib.md` §2 nevertheless lists `unreachable` among the key contents of `std/assert`; see L-assert-1.

## Import

```
use a = include(std/assert.sc);
```

The macros are called qualified, `a.assert(x > 0);`, like any `comptime fn` of an imported module. An unqualified `include(std/assert.sc);` (the form without `use`) brings the same names into scope unqualified, so `assert(x > 0);` works (`spec/language.md` §3.3).

## Types

None. The module declares one constant:

```
pub const DEBUG_ASSERTIONS: bool = target.DEBUG;   // target = include(std/target.sc); `DEBUG` is declared in target.md §3
```

`true` in a debug build and `false` in a release build. A `bool` constant: `Copy`, `Send`, `Sync`.

## Requirements

None declared. `assert_eq` and `assert_ne` use the built-in `==` and `!=` of the operand type (`spec/language.md` §7.1), which on a type parameter resolves through the prelude requirement `PartialEq(T)` (`spec/generics.md` §4), and the requirement `Format(T)` of `std/fmt` for the failure report; no satisfaction is provided beyond that.

## Why macros, and how they behave

Each operation is a compile-time function (`comptime fn`, `spec/language.md` §3.5) that returns a statement, not an ordinary function, for three reasons:
1. A function call would report the trap at the line of the `trap(...)` inside the library. A macro expansion places the `trap` at the call site, so the diagnostic of §14.4 (`file:line:col: trap: explicit: message`) names the line of the failing assertion (L-assert-2).
2. Arguments are syntax, so `debug_assert` can leave its condition unevaluated when disabled, and `assert_eq` can evaluate each operand exactly once.
3. `assert` and `assert_msg` pass a literal `str(static)` to `trap` without a run-time string; the value-printing forms call the `fail_eq`/`fail_ne` helpers instead.

A call is a statement: `assert(cond);`. Used in an expression position it is E310 (a statement where an expression is required). The condition has type `bool` (E300 otherwise). Hygiene: the expansion's temporaries cannot capture or shadow call-site names (`spec/language.md` §3.5).

## Functions (macros)

```
pub comptime fn assert(cond: expr) -> stmt
pub comptime fn assert_msg(cond: expr, msg: expr) -> stmt
pub comptime fn assert_eq(left: expr, right: expr) -> stmt
pub comptime fn assert_ne(left: expr, right: expr) -> stmt
pub comptime fn debug_assert(cond: expr) -> stmt
pub comptime fn debug_assert_msg(cond: expr, msg: expr) -> stmt
pub comptime fn debug_assert_eq(left: expr, right: expr) -> stmt
pub comptime fn debug_assert_ne(left: expr, right: expr) -> stmt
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
      if !(_l == _r) { assert.fail_eq(&_l, &_r, TEXT, LOC); }
  }
  ```
  where `TEXT` is the source text of the comparison (`meta.text_of(left)`, `" == "`, `meta.text_of(right)`, joined at compile time, Q153) and `LOC` is the call-site `Location` (`file()`, `line()`, `meta.column()`, Q153). On failure the program traps (Q160) with the message `assertion failed: {TEXT}`, a newline, `  left: {a}`, a newline and ` right: {b}`, where `{a}` and `{b}` are the `Display` formats of the two values (`std/fmt`); the trap routine escapes the newlines as `\x0a` when it writes the line (`spec/language.md` §14.4). `left` then `right` are each evaluated exactly once, in that order (`spec/language.md` §7.5), and moved or copied into hygienic temporaries. `==` must be defined for their common type: integers, floats (IEEE: `assert_eq` of two NaNs fails), `bool`, `char`, plain enums, `ptr(T)`, `str`, slices, arrays, tuples, `Option`, `Result`, `String`, `Vec(T)` and any type with a `PartialEq` satisfaction (content equality, Q140), or an abstract `T` under `where PartialEq(T)`; for a struct or payload enum without a `PartialEq` satisfaction the expansion is E300. The type must also satisfy `Format(T)` (`std/fmt`), because the failure report prints both values; a type without one (for example `ptr(T)`) is E505 at the `fail_eq` call. The comparison `_l == _r` borrows the temporaries (`equals(&_l, &_r)`, `spec/language.md` §7.1), so operands of a move-only type are bound by value, compared through borrows and dropped at the end of the block.
- **`assert_ne(left, right)`**: `!(_l != _r)` i.e. traps when `_l == _r`, through `assert.fail_ne(&_l, &_r, TEXT, LOC)` with the same message layout (`assertion failed: {TEXT}`, then the two values, with `!=` in `TEXT`); same operand rules, including `Format(T)`.
- **Failure helpers (Q160).** The macros call two ordinary library functions, out of line:
  ```
  pub fn fail_eq(T: type, a: ref(T), b: ref(T), text: str(static), at: Location) diverges where Format(T);
  pub fn fail_ne(T: type, a: ref(T), b: ref(T), text: str(static), at: Location) diverges where Format(T);
  ```
  They are cold paths and must not be inlined (a library requirement, not a language rule); each is `diverges` (`spec/language.md` §6.3, Q149), so the generated C prototype may carry `SC_NORETURN`. The body declares `var buf: [256]u8`, formats `assertion failed: {text}\n  left: {a}\n right: {b}` into it through a `SliceWriter` (`std/rw`, Q171) over `^buf[..]`, stops quietly when the writer reports a full buffer (`IoErrKind.WriteZero`, carried as `FmtErr.Sink`; the message is truncated, never lost), and calls `trap` with the bytes written (a `str(a)` over the buffer, valid until the trap routine has read it, `spec/language.md` §14.4). `at` is the call-site position, which the report carries because a `trap` inside the helper would otherwise name the library line; the helper writes it as the first line of the message, `{file}:{line}:{col}`. The buffer size 256 is a library constant of `std/assert`, not a language rule. Library bounds failures use the same helper pattern.
- **`debug_assert*`**: the same checks, guarded by the constant:
  ```
  if DEBUG_ASSERTIONS { <the expansion of the matching assert> }
  ```
  When `DEBUG_ASSERTIONS` is `false` the operands are **not evaluated** (as with C `assert` under `NDEBUG`), so they must not carry effects the program relies on. They are still parsed, type-checked and borrow-checked, so a release build cannot silently stop compiling the check (the `if` is on a constant, which the C compiler removes). No other effect on the build.
- `assert` and `assert_msg` messages are `str(static)` strings fixed at compile time; only `assert_eq` and `assert_ne` embed operand values (through `fail_eq`/`fail_ne`, Q160, L-assert-5). The condition's source text is available as `meta.text_of(cond)` (Q153, L-assert-2), a `str(static)` that a macro can pass as the message.

### Interaction with the checker

An `assert` expands to an `if` whose branch diverges (`trap` is a diverging call, `spec/language.md` §8.2, Q133; the borrow checker treats it as an exit edge without drops). The fall-through rule of `spec/rules.md` C.3 (after `if c { ... }` with no `else`, where every path through the body leaves the block, the rest has the fact `c` false) covers a body that ends in a diverging call (Q149, L-assert-4), so `assert(i < n);` makes `i < n` a fact that discharges a later `requires(i < n)` statically, and an `assert(false)`-like condition that is provably false is reported statically like any dead check.

A failing assertion is reported by the trap routine of §14.4: one line to standard error written with `fwrite`, with control bytes escaped and a long message truncated to 1024 bytes, then `abort()`; no allocation is needed, which is why assertions are usable in freestanding code (`assert_eq` and `assert_ne` need `std/fmt`, which is Tier 1 and allocation-free, and a 256-byte stack buffer).

## Errors

None: the module has no error type and no function returns a `Result`; a failing check traps (§14.4). Diagnostics raised by misuse: E300 (`cond` is not `bool`; `msg` is not `str(static)`; operands of different types or without `==`), E310 (a macro call in expression position), E512 (`assert_eq` in a generic body on a `T` without a `PartialEq(T)` constraint: the `==` is not allowed there), E505 (an instantiation of such a body whose `T` has no satisfaction, or an `assert_eq`/`assert_ne` operand type without `Format(T)`), E603 (the build constant read in compile-time code that needs an evaluation it cannot make).

## Safety

All macros are safe and expand to safe code (their tokens carry the macro's own safety context; operands carry the call site's, `spec/language.md` §3.5, Q58). A caller's operand that needs `unsafe` (a raw-pointer dereference) is allowed only when the call is already inside `unsafe`. No `unsafe` surface of the module, no `unsafe satisfy`.

## C lowering and platform

The expansion is ordinary SafeC, so it lowers like any `if` and `trap` (§14.4): a test, a call to the trap routine with the file, line, column and message, and `abort()`. `DEBUG_ASSERTIONS` is a `static const` folded by the C compiler. Cost when passing: one compare-and-branch. Freestanding targets: the trap routine's use of `fwrite` and `abort` is the one dependency, as for every trap; a freestanding build may substitute its own trap handler (`spec/language.md` §14.4 leaves the routine to the implementation).

## Examples

```
use a = include(std/assert.sc);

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

- **L-assert-1** (conflict, `spec/stdlib.md` §2). **Resolved in consistency pass:** the `std/assert` row of `stdlib.md` §2 now lists `assert`, `assert_msg`, `assert_eq`, `assert_ne` and the `debug_` forms with the note that `unreachable` and `trap` stay prelude (`spec/language.md` §13.1, Q133, cannot be redeclared), so the module neither provides nor re-exports them.
- **L-assert-2.** **Resolved (Q153):** (a) `file()`, `line()` and `meta.column()` in a spliced quote, and the position of a `trap` it expands to, denote the outermost call in run-time code of the expansion, i.e. the assertion's call site (`spec/language.md` §3.5); (b) `meta.text_of(e: token) -> str(static)` returns the source text of the condition (comments removed, whitespace runs collapsed), so a message can name the failing condition.
- **L-assert-3.** Resolved in consistency pass: option (a) was adopted, `target.DEBUG` is declared in `target.md` §3 (`bool`, default `true`, `--release` makes it `false`, stated in the build report). Original question: there is no standard debug/release switch: `std/target` listed `ARCH`, `OS`, `ENDIAN`, `PTR_BITS`, `HAS_GC`, `HAS_THREADS` only. Options: (a) add `target.DEBUG` (a `bool` set by a compiler flag, default `true`, off with `--release`); (b) a separate `pragma`; (c) none (assertions always on). Recommendation: (a), with the report stating `debug assertions disabled` like `--f-disable-boundscheck` (`spec/language.md` §15.3), since a release build changes which checks run.
- **L-assert-4.** **Resolved (Q149):** a branch that leaves the block by `return`, a diverging call, `break` or `continue` contributes the negated condition after the `if` (`spec/rules.md` C.3); `assert` discharges `requires`.
- **L-assert-5.** **Resolved (Q160):** option (c): `trap(msg: str(a))` takes any lifetime, and `assert_eq`/`assert_ne` format both values into a 256-byte stack buffer through `fail_eq`/`fail_ne` (`std/rw` `SliceWriter`, Q171), then trap with the written bytes; the trap routine writes with `fwrite`, escapes control bytes and truncates at 1024 bytes (`spec/language.md` §13.1, §14.4).
- **L-assert-6.** **Resolved (Q140):** `str`, slices, arrays, tuples, `Option`/`Result`, `String` and `Vec(T)` have content `PartialEq` through borrowed operands, so `assert_eq(name, "x")` on text works as written; structs without a satisfaction remain E300.
