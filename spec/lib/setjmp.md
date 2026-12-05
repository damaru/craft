# std/setjmp: `JmpBuf`, the `setjmp` intrinsic and `longjmp` (all `unsafe`)

Date: 2026-12-05
Status: Specified-anchor
Tier: 1 (no allocator). The items are **capability-backed**: they need the target capability `c_setjmp`, because C99 does not require `<setjmp.h>` of a freestanding target (Q172, L-setjmp-3). Importing the module is never E214; a use without the capability is E214 at the use, and the diagnostic propagates through the per-function summaries of the callers (`spec/bindings.md` §1.4)
Anchor: `spec/errors.md` §5 (normative); `spec/language.md` Q131, Q133, §13.4, §8.2, §8.6, §15.2 (E407); `spec/concurrency.md` §3 (table row `JmpBuf`)
Depends on: none
Replaces: `<setjmp.h>` (`jmp_buf`, `setjmp`, `longjmp`)

## Purpose and scope

SafeC has no exceptions and no unwinding (`errors.md` §1); recoverable errors are values. `setjmp`/`longjmp` exist for the rare cases that cannot be written that way: a non-local exit out of deeply nested foreign or callback code, an embedded "reset to a known point" handler, or interfacing with a C library that itself longjmps. Safe code never uses them (`errors.md` §5).

This module is the only interface. `cinclude(setjmp.h)` does not translate `setjmp` (C99 allows it to be only a macro) or `jmp_buf` (an array type), and `prelude/c99.sc` has no entry for either (`language.md` §13.4, Q131). Every call is allowed only inside `unsafe`.

Not in scope: catching traps (a trap ends the program and cannot be caught, `language.md` §14.4; `longjmp` is not a trap handler); signal-handler jumps (`sigsetjmp`/`siglongjmp`, POSIX, not provided); coroutines or task switching (`std/sync`, structured concurrency); cleanup of owners on a jump (none is performed).

## Import

```
use sj = include(std/setjmp.sc);
```

(The standard library is imported with the bare form including the extension, `language.md` §3.3, Q157, L-setjmp-6; `std/setjmp` is a compiler-provided unit, `modules-and-tooling.md` §5.) After the import: `sj.JmpBuf`, `sj.setjmp`, `sj.longjmp`. The qualifier is `sj` in `errors.md`; `use setjmp = ...` is also valid since `setjmp` is not a prelude name.

## Types

```
pub struct JmpBuf;   // intrinsic type declaration (Q147, Q157): the compiler gives the representation; lowers to struct { jmp_buf b; }
```

- **Storage-only.** `JmpBuf` is `Zeroable`, so `var jb: sj.JmpBuf;` declares one (`language.md` §6.1). It is **not** `Copy`, not `Send`, not `Sync` (`concurrency.md` §3 table), and needs no drop. It has no field list, so there is no struct literal; the only way to create one is a zero-initialised declaration. A zeroed `JmpBuf` is not yet a valid jump target: it becomes one only through a `setjmp` call.
- Copying a `JmpBuf` is not possible (moving one is a move of storage and invalidates nothing in C terms, but a buffer must be used where it was filled, so keep it in place and pass `&JmpBuf`). A `JmpBuf` in a struct, a global (`var`, `unsafe` access only, `language.md` §6.4) or on the heap is allowed.
- It is not C-ABI-compatible by value: it is not an opaque foreign type (`language.md` §13.3) because it has storage; foreign code receives it only through `ptr(JmpBuf)`.
- Size and alignment are those of the target's `jmp_buf` (§14.3); they are not part of the language. The "Copy only structurally" rule (`language.md` §9.8) would make a struct of a `Copy` C array `Copy`, so `JmpBuf` is a compiler-known type declared with the intrinsic type form `pub struct JmpBuf;` (no field list), legal only in a compiler-provided unit (E116 elsewhere); the compiler gives it `Zeroable` and no `Copy`, `Send`, `Sync` or `Drop`, and it can be used as a type argument (`Atomic(T)`, `Task(s, R)`, ...) like any struct (L-setjmp-4, Q157).

## Requirements

None declared and none satisfied beyond the structural prelude facts above. In particular there is no `Drop` satisfaction (the buffer owns nothing) and no `unsafe satisfy Send/Sync`: `JmpBuf` is neither.

## Functions and methods

```
pub unsafe fn setjmp(buf: ^JmpBuf) -> c_int;               // compiler intrinsic, lowered inline to setjmp(buf->b)
pub unsafe fn longjmp(buf: &JmpBuf, val: c_int) diverges;  // lowers to longjmp(buf->b, val); never returns (a diverging call, Q133, Q149)
```

### `setjmp`

- A **compiler intrinsic**, not a callable function: it cannot be named as a function value, passed, stored or wrapped, because C99 requires the `setjmp` invocation to be in the frame that is jumped back to (C99 7.13.1.1). It is lowered inline at the call site.
- Records the calling environment in `buf` and returns `0` on the direct call. Returns again, with a non-zero value, when `longjmp` is later called with the same buffer. Takes `^JmpBuf`, so the call exclusively borrows the buffer only for its duration.
- **Allowed positions** (errors.md §5, C99 7.13.1.1): the whole controlling expression of `if`, `match` or `while`, either alone or compared with an integer constant expression by a relational or equality operator, or the operand of `!` in such a position; or an expression statement on its own. Any other use (as a value, an argument, in an initializer, in a larger expression, or named without a call) is **E407**.
- **Transparent `unsafe` (Q157).** An `unsafe` block whose entire content is a tail `setjmp(...)` call counts as that call for E407, in every allowed position including the comparison and negated forms (`match unsafe { sj.setjmp(^jb) } { ... }`, `unsafe { sj.setjmp(^jb) } == 0`); it is lowered bare. A block with anything else (even a `let`-style declaration) or a nested transparent block is E407.
- **Binding the result (Q157).** A `match` on `setjmp` has only integer-literal arms (or-patterns of literals are allowed) and a required `default`, and lowers to a C `switch`; a binding pattern, a guard, or a `default` that names the value uses it as a value and is E407 (pass data through a field written before `longjmp`). The `if` forms lower to `if`.
- **Locals modified after the call.** C99 7.13.2.1p3 makes the value of a non-`volatile` automatic object that was modified between `setjmp` and `longjmp` indeterminate. In a function that calls `setjmp` the compiler lowers every local assigned after the `setjmp` call with the C `volatile` qualifier. This is a lowering rule; SafeC has no `volatile` qualifier (`language.md` §4.7).
- **Owners and `defer` forbidden in the setjmp function.** A function that calls `setjmp` may not declare owner locals (`own(T)` or any `Drop` type) or contain `defer`, because their drop state would be lost by a jump; violating this is **E407**. Keep such state in a callee.

### `longjmp`

- Restores the environment recorded by the `setjmp` that filled `buf`, making that `setjmp` return `val`. `val == 0` returns `1` at the `setjmp` site (C99 7.13.2.1). Takes a shared borrow so it can be called from callees that were handed `&JmpBuf`.
- It is a **diverging call** (`language.md` §8.2, Q133): it is accepted where any type is expected, and no code after it on the same path is reachable. For the borrow checker it is an exit edge without drops.
- **Preconditions** (undefined behaviour if violated, C99 7.13.2.1p2; the checker does not track them, they are the `unsafe` caller's obligation): `buf` was filled by `setjmp`; the function that called `setjmp` on it has not returned; the jump does not enter a scope that `setjmp` was not in; the call is on the same thread.
- **No drops on the jump (Q186).** `longjmp` must not cross a frame with live owners, lock or other guards, or `defer`s: it bypasses their scope-end drops (`borrow-checker.md` §10.3) and `defer` blocks do not run, and a violation is undefined behaviour (`errors.md` §5). Jumping into an owned scope, or into a function whose `setjmp` call has returned, is likewise undefined behaviour (same restriction as `goto`, `language.md` §8.6).
- **No jump out of a `scope` or a task (Q186).** `longjmp` must not leave a `scope` body or a task: that skips the join barrier while the children still reference the frame, and a jump between tasks or threads is undefined. A violation is undefined behaviour.
- Both operations: no allocation, O(1) (a register/stack-pointer save and restore), not cancellation points, and the module has no safe API.

## Errors

- The module defines no error type and returns no `Result`; a failed jump is undefined behaviour, not an error value.
- Diagnostics: **E400** (any call of `setjmp` or `longjmp` outside `unsafe`); **E407** (`setjmp` outside the allowed positions, used as a value or function value, or in a function with an owner local or a `defer`). A `setjmp` in a position C99 allows but that the checker cannot see through (for example behind a macro-like `fn @`) is E407.
- No traps. `longjmp` does not trap and a trap does not `longjmp`.

## Safety

- The whole module is the `unsafe` surface; every operation is `unsafe`.
- What the safe language relies on: nothing. No safe API takes a `JmpBuf`; a program that uses the module takes on the obligations above. The checker still sees `jb` as an ordinary local or place: `^jb` and `&jb` are checked for the call, and a `ref(a, JmpBuf)` cannot outlive the frame that owns the local, so the "frame has returned" case is excluded for a local buffer reached through a borrow. A buffer stored in a global, a struct or the heap escapes that protection (the anchor allows it and says use after the frame returns is undefined).
- Interaction with other mechanisms: a jump over frames that hold a `Mutex` guard, `Rc`, `Arena`, open files or any `Drop` value is undefined behaviour (Q186; in practice they leak or stay locked); a jump out of a thread's frames to another thread's buffer is undefined; `gc` handles on the skipped frames are collected normally (the collector scans stacks conservatively).

## C lowering and platform

- `JmpBuf` lowers to `struct { jmp_buf b; }` with a C99 `<setjmp.h>` include (the §6.8 name of the struct is mangled). `setjmp(^jb)` lowers to `setjmp(jb.b)` / `setjmp(buf->b)` inline in the calling function so the call stays in the frame that is jumped back to; `longjmp(&jb, v)` lowers to `longjmp(jb.b, v)`. Locals assigned after the `setjmp` call are emitted `volatile`.
- Requires the target capability `c_setjmp` (Q172). C99 7.13 is not among the headers a freestanding implementation must provide (C99 4p6), so the capability is a field of the target file: true by default on hosted presets and on newlib and picolibc, false where the toolchain has no `<setjmp.h>`. `<setjmp.h>` is included only in the C output of units that use `JmpBuf`, `setjmp` or `longjmp`; the capability has no `none` stub (there is nothing to link). A use of any item in a build whose configuration has `c_setjmp` false is E214 at the use, and a function that calls such an item carries the requirement in its interface summary, so the error is reported at the first use in the user's code and not at the import (L-setjmp-3).

## Examples

```
use sj = include(std/setjmp.sc);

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

- **L-setjmp-1** **Resolved (Q157):** an `unsafe` block whose entire content is a tail `setjmp(...)` call is transparent for E407, including the comparison and negated forms; any other content is E407.
- **L-setjmp-2** **Resolved (Q157):** a `match` on `setjmp` has only integer-literal arms (or-patterns allowed) plus a required `default`; binding patterns, guards and a `default` that names the value are E407.
- **L-setjmp-3** Tier. The catalogue puts `std/setjmp` in Tier 1 (freestanding), but `<setjmp.h>` is outside the C99 freestanding set. Options: a `HAS_SETJMP` constant in `std/target` and a compile error on its absence; or re-tier to hosted. Recommend the `std/target` constant. **Resolved (Q172):** `std/setjmp` stays Tier 1; a target capability `c_setjmp` (constant `HAS_C_SETJMP`) with no stub gates it, a use without it is E214 at the use (propagated through the summaries), and `<setjmp.h>` is included only in units that use it.
- **L-setjmp-4** **Resolved (Q157):** `JmpBuf` is a compiler-known type declared by the intrinsic type form `pub struct JmpBuf;` in the compiler-provided unit `std/setjmp` (`language.md` §3.1, Q147).
- **L-setjmp-5** `longjmp` out of a `scope` (structured concurrency) and across `Drop` frames is undefined here (new). Alternative: forbid by a lint when `longjmp` appears in a function called from a `scope` body. Recommend leaving it to `unsafe` caller responsibility. **Resolved (Q186):** `longjmp` has an `unsafe` precondition: it must not leave a `scope` body or task and must not cross a frame with live owners, guards or `defer`s; a violation is undefined behaviour (`errors.md` §5); no lint is added.
- **L-setjmp-6** **Resolved (Q157):** standard library imports use the bare form with the extension, `include(std/setjmp.sc)` (`language.md` §3.3); `errors.md` §5 and the README convention are corrected.
