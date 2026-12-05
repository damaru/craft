# std/setjmp: `JmpBuf`, the `setjmp` intrinsic and `longjmp` (all `unsafe`)

Date: 2026-12-05
Status: Specified-anchor
Tier: 1 (catalogue), but C99 does not require `<setjmp.h>` of a freestanding target (L-setjmp-3)
Anchor: `spec/errors.md` §5 (normative); `spec/language.md` Q131, Q133, §13.4, §8.2, §8.6, §15.2 (E407); `spec/concurrency.md` §3 (table row `JmpBuf`)
Depends on: none
Replaces: `<setjmp.h>` (`jmp_buf`, `setjmp`, `longjmp`)

## Purpose and scope

SafeC has no exceptions and no unwinding (`errors.md` §1); recoverable errors are values. `setjmp`/`longjmp` exist for the rare cases that cannot be written that way: a non-local exit out of deeply nested foreign or callback code, an embedded "reset to a known point" handler, or interfacing with a C library that itself longjmps. Safe code never uses them (`errors.md` §5).

This module is the only interface. `cinclude(setjmp.h)` does not translate `setjmp` (C99 allows it to be only a macro) or `jmp_buf` (an array type), and `prelude/c99.sc` has no entry for either (`language.md` §13.4, Q131). Every call is allowed only inside `unsafe`.

Not in scope: catching traps (a trap ends the program and cannot be caught, `language.md` §14.4; `longjmp` is not a trap handler); signal-handler jumps (`sigsetjmp`/`siglongjmp`, POSIX, not provided); coroutines or task switching (`std/sync`, structured concurrency); cleanup of owners on a jump (none is performed).

## Import

```
use sj = include("std/setjmp.sc");
```

(`errors.md` §5 writes the path bare, `include(std/setjmp)`; the quoted form follows `lib/README.md`, L-setjmp-6.) After the import: `sj.JmpBuf`, `sj.setjmp`, `sj.longjmp`. The qualifier is `sj` in `errors.md`; `use setjmp = ...` is also valid since `setjmp` is not a prelude name.

## Types

```
pub struct JmpBuf { /* private: the C jmp_buf storage */ }   // lowers to struct { jmp_buf b; }
```

- **Storage-only.** `JmpBuf` is `Zeroable`, so `var jb: sj.JmpBuf;` declares one (`language.md` §6.1). It is **not** `Copy`, not `Send`, not `Sync` (`concurrency.md` §3 table), and needs no drop. Its field is private, so there is no struct literal outside `std/setjmp`; the only way to create one is a zero-initialised declaration. A zeroed `JmpBuf` is not yet a valid jump target: it becomes one only through a `setjmp` call.
- Copying a `JmpBuf` is not possible (moving one is a move of storage and invalidates nothing in C terms, but a buffer must be used where it was filled, so keep it in place and pass `&JmpBuf`). A `JmpBuf` in a struct, a global (`var`, `unsafe` access only, `language.md` §6.4) or on the heap is allowed.
- It is not C-ABI-compatible by value: it is not an opaque foreign type (`language.md` §13.3) because it has storage; foreign code receives it only through `ptr(JmpBuf)`.
- Size and alignment are those of the target's `jmp_buf` (§14.3); they are not part of the language. The "Copy only structurally" rule (`language.md` §9.8) would make a struct of a `Copy` C array `Copy`, so the compiler recognises `JmpBuf` as a built-in storage type (L-setjmp-4).

## Requirements

None declared and none satisfied beyond the structural prelude facts above. In particular there is no `Drop` satisfaction (the buffer owns nothing) and no `unsafe satisfy Send/Sync`: `JmpBuf` is neither.

## Functions and methods

```
pub unsafe fn setjmp(buf: ^JmpBuf) -> c_int;               // compiler intrinsic, lowered inline to setjmp(buf->b)
pub unsafe fn longjmp(buf: &JmpBuf, val: c_int) -> void;   // lowers to longjmp(buf->b, val); never returns
```

### `setjmp`

- A **compiler intrinsic**, not a callable function: it cannot be named as a function value, passed, stored or wrapped, because C99 requires the `setjmp` invocation to be in the frame that is jumped back to (C99 7.13.1.1). It is lowered inline at the call site.
- Records the calling environment in `buf` and returns `0` on the direct call. Returns again, with a non-zero value, when `longjmp` is later called with the same buffer. Takes `^JmpBuf`, so the call exclusively borrows the buffer only for its duration.
- **Allowed positions** (errors.md §5, C99 7.13.1.1): the whole controlling expression of `if`, `match` or `while`, either alone or compared with an integer constant expression by a relational or equality operator, or the operand of `!` in such a position; or an expression statement on its own. Any other use (as a value, an argument, in an initializer, in a larger expression, or named without a call) is **E407**.
- (new) A `match` on `setjmp` lowers to a C `switch`; its arms are integer literals, `default` or `_`. A binding pattern that would name the returned value uses it as a value and is E407.
- **Locals modified after the call.** C99 7.13.2.1p3 makes the value of a non-`volatile` automatic object that was modified between `setjmp` and `longjmp` indeterminate. In a function that calls `setjmp` the compiler lowers every local assigned after the `setjmp` call with the C `volatile` qualifier. This is a lowering rule; SafeC has no `volatile` qualifier (`language.md` §4.7).
- **Owners and `defer` forbidden in the setjmp function.** A function that calls `setjmp` may not declare owner locals (`own(T)` or any `Drop` type) or contain `defer`, because their drop state would be lost by a jump; violating this is **E407**. Keep such state in a callee.

### `longjmp`

- Restores the environment recorded by the `setjmp` that filled `buf`, making that `setjmp` return `val`. `val == 0` returns `1` at the `setjmp` site (C99 7.13.2.1). Takes a shared borrow so it can be called from callees that were handed `&JmpBuf`.
- It is a **diverging call** (`language.md` §8.2, Q133): it is accepted where any type is expected, and no code after it on the same path is reachable. For the borrow checker it is an exit edge without drops.
- **Preconditions** (undefined behaviour if violated, C99 7.13.2.1p2; the checker does not track them, they are the `unsafe` caller's obligation): `buf` was filled by `setjmp`; the function that called `setjmp` on it has not returned; the jump does not enter a scope that `setjmp` was not in; the call is on the same thread.
- **No drops on the jump.** Calling `longjmp` across a scope that holds live owner locals bypasses their scope-end drops (`borrow-checker.md` §10.3) and `defer` blocks do not run; what they hold is leaked. Jumping into an owned scope, or into a function whose `setjmp` call has returned, is undefined behaviour (same restriction as `goto`, `language.md` §8.6).
- (new) Jumping out of a `scope` block of structured concurrency, or between tasks, skips its join barrier and is undefined.
- Both operations: no allocation, O(1) (a register/stack-pointer save and restore), not cancellation points, and the module has no safe API.

## Errors

- The module defines no error type and returns no `Result`; a failed jump is undefined behaviour, not an error value.
- Diagnostics: **E400** (any call of `setjmp` or `longjmp` outside `unsafe`); **E407** (`setjmp` outside the allowed positions, used as a value or function value, or in a function with an owner local or a `defer`). A `setjmp` in a position C99 allows but that the checker cannot see through (for example behind a macro-like `fn @`) is E407.
- No traps. `longjmp` does not trap and a trap does not `longjmp`.

## Safety

- The whole module is the `unsafe` surface; every operation is `unsafe`.
- What the safe language relies on: nothing. No safe API takes a `JmpBuf`; a program that uses the module takes on the obligations above. The checker still sees `jb` as an ordinary local or place: `^jb` and `&jb` are checked for the call, and a `ref(a, JmpBuf)` cannot outlive the frame that owns the local, so the "frame has returned" case is excluded for a local buffer reached through a borrow. A buffer stored in a global, a struct or the heap escapes that protection (the anchor allows it and says use after the frame returns is undefined).
- Interaction with other mechanisms: a jump over frames that hold a `Mutex` guard, `Rc`, `Arena`, open files or any `Drop` value leaks them or leaves them locked; a jump out of a thread's frames to another thread's buffer is undefined; `gc` handles on the skipped frames are collected normally (the collector scans stacks conservatively).

## C lowering and platform

- `JmpBuf` lowers to `struct { jmp_buf b; }` with a C99 `<setjmp.h>` include (the §6.8 name of the struct is mangled). `setjmp(^jb)` lowers to `setjmp(jb.b)` / `setjmp(buf->b)` inline in the calling function so the call stays in the frame that is jumped back to; `longjmp(&jb, v)` lowers to `longjmp(jb.b, v)`. Locals assigned after the `setjmp` call are emitted `volatile`.
- Requires hosted C99 `<setjmp.h>`. C99 7.13 is not among the headers a freestanding implementation must provide (C99 4p6), so on a target without it the import is rejected (L-setjmp-3).

## Examples

```
use sj = include("std/setjmp.sc");

fn work(jb: &sj.JmpBuf) {
    unsafe { sj.longjmp(jb, 3); }          // diverges; frames between are not unwound
}

fn run() -> i32 {
    var jb: sj.JmpBuf;                     // zero-initialised storage
    var stage: i32 = 0;                    // assigned after setjmp: lowered volatile
    unsafe {
        match sj.setjmp(^jb) {             // allowed: the whole controlling expression
            0 => {
                stage = 1;
                work(&jb);
                return 0;                  // not reached
            }
            default => { return stage * 10 + 1; }   // runs after longjmp: stage is 1
        }
    }
}
```

```
fn bad() -> i32 {
    var jb: sj.JmpBuf;
    const v: c_int = unsafe { sj.setjmp(^jb) };   // E407: used as a value
    const s = String.new();                       // E407 as well: an owner local in a setjmp function
    return v as i32;
}
```

## Open questions

- **L-setjmp-1** `setjmp` is allowed only inside `unsafe` (E400) and only as a whole controlling expression (E407). `match unsafe { sj.setjmp(^jb) } { ... }` wraps the call in a block expression, so it is not literally the controlling expression. This file accepts the enclosing-`unsafe`-statement form of the example. Options: treat a block whose tail is the call as transparent; or require the enclosing form only. Recommend transparency for a block whose only content is the call.
- **L-setjmp-2** Reading the `longjmp` value: C99 forbids storing `setjmp`'s result, so only comparisons and `match` literals can see it. This file makes a binding pattern E407. Alternative: lower a binding arm to `switch` with a recomputed value (not possible in C99). Recommend keeping the restriction.
- **L-setjmp-3** Tier. The catalogue puts `std/setjmp` in Tier 1 (freestanding), but `<setjmp.h>` is outside the C99 freestanding set. Options: a `HAS_SETJMP` constant in `std/target` and a compile error on its absence; or re-tier to hosted. Recommend the `std/target` constant.
- **L-setjmp-4** Structural property rules (`language.md` §9.8, §6.1) cannot express "Zeroable, not Copy, no drop, size of `jmp_buf`" for a struct whose field is C storage. The anchor requires exactly those properties, so the compiler must recognise `JmpBuf`. Confirm it is a compiler-known type (like `Atomic(T)`), not a plain struct.
- **L-setjmp-5** `longjmp` out of a `scope` (structured concurrency) and across `Drop` frames is undefined here (new). Alternative: forbid by a lint when `longjmp` appears in a function called from a `scope` body. Recommend leaving it to `unsafe` caller responsibility.
- **L-setjmp-6** Path spelling: `errors.md` §5 writes `include(std/setjmp)` (bare path); `lib/README.md` writes `include("std/<name>.sc")`. Both are `import_path` forms (`grammar.md` §2.1); the bare form omits `.sc`. Pick one spelling for the library.
