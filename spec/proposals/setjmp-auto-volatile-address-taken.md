# Proposal: Extend `setjmp` Auto-`volatile` to Address-Taken and Mutably-Borrowed Locals

Status: **Adopted and implemented (ISS-709, M5/M6, 2026-12-20)** — normative contract in `spec/errors.md` §5; `E407` check and auto-volatile lowering implemented.
Target phase: **M6 (`emit-build` — Tier 3, order #10)** — M6 owns `std/setjmp.sc` and its C99 lowering (SI-036); enforce the E407 ban on mutable/address-taken locals across `setjmp` when implementing it in M6.
Amends: `spec/errors.md` §5; `spec/language.md` §14.

---

## 1. Problem

`spec/errors.md` §5 states:

> **Locals modified between `setjmp` and `longjmp`.** C99 7.13.2.1p3 makes the value of a non-`volatile` automatic object modified between the `setjmp` call and the `longjmp` indeterminate. In a function that calls `setjmp`, the compiler therefore lowers **every local that is assigned after the `setjmp` call** with the C `volatile` qualifier.

Checking only direct assignments to a local after `setjmp` is **unsound under C99 §7.13.2.1p3**. A local variable can be modified between `setjmp` and `longjmp` *without* a syntactic assignment to the variable name in the calling function:

```safec
use sj = include(std/setjmp.sc);

fn helper(out: ^i32, jb: ^sj.JmpBuf) -> void {
    *out = 42;
    unsafe { sj.longjmp(jb, 1); }
}

fn f() -> i32 {
    var jb: sj.JmpBuf;
    var count: i32 = 0;       // Never directly assigned after setjmp!
    if unsafe { sj.setjmp(^jb) } == 0 {
        helper(^count, ^jb);  // Modifies `count` indirectly before longjmp
    }
    return count;             // C99 UB if `count` is not `volatile`!
}
```

Similarly, a local whose address was taken *before* `setjmp` (`const p: ptr i32 = ^count;`) and written through `*p` or a callback after `setjmp`, or a local of an interior-mutable type (`Cell(i32)`) mutated via `&count`, is modified between `setjmp` and `longjmp` without a direct assignment to `count` after `setjmp`.

---

## 2. Design Options

### Option A: Mark Every Non-`JmpBuf` Mutable or Address-Taken Local `volatile` — **Recommended**
In any function that calls `sj.setjmp`, the compiler marks a local variable `x` as C `volatile` if **any** of the following hold:
1. `x` is directly assigned (including compound assignment `+=`, field assignment `x.f = ...`, or index assignment `x[i] = ...`) anywhere reachable after a `setjmp` call; OR
2. `x` has an exclusive borrow (`^x`, `^x.f`, `^x[i]`) or raw pointer (`ptr`) formed anywhere in the function (before or after `setjmp`); OR
3. `x` is of an interior-mutable type (e.g., `Cell`, `RefCell`, `Atomic`) and has a shared borrow (`&x`) formed anywhere in the function.

*(Note: `jb: sj.JmpBuf` itself is excluded from `volatile`, since C99 `setjmp(jmp_buf)` takes non-`volatile` `jmp_buf`.)*

When passing a `volatile`-lowered local's address to a function taking `^T` or `ptr T` (or reading it), note that C99 does **not** allow passing `volatile T *` to `T *` without a cast, and accessing a `volatile` object through a non-`volatile` lvalue is C99 §6.7.3p5 UB!

**Crucial C99 catch:** Simply adding `volatile` to `count` in `f()` and then passing `(int32_t *)&count` to `helper(int32_t *out)` is *still* C99 UB (§6.7.3p5: "If an attempt is made to refer to an object defined with a volatile-qualified type through use of an lvalue with non-volatile-qualified type, the behavior is undefined")!

Therefore, we must handle the two cases differently:
- **Case 1 (Directly assigned, never address-taken):** Lower as `volatile T x;` directly. Every read/write in the function is through the `volatile` lvalue—100% strictly conforming C99.
- **Case 2 (Address-taken / mutably-borrowed / interior-mutable-borrowed):** Passing a `volatile` object's address to a non-`volatile` callee violates C99 §6.7.3p5. Instead, there are two clean, strictly conforming C99 solutions:
  - **2a (Recommended):** Reject taking a mutable borrow (`^x`), raw pointer (`ptr`), or interior-mutable shared borrow (`&x`) of a local in a function that calls `setjmp` if that local is read on the `setjmp != 0` recovery path (**E407**), directing the user to store cross-jump mutable state in a caller-provided buffer / heap / `struct` passed by `^S` parameter (which is *not* an automatic object of the `setjmp` frame and therefore immune to C99 §7.13.2.1p3!).
  - **2b (Alternative):** Heap- or parameter-spill address-taken locals, which violates SafeC's zero-hidden-allocation rule.

Option **2a** is completely honest, strictly conforming C99, zero hidden allocation, and eliminates both the §7.13.2.1p3 and §6.7.3p5 UB traps at compile time.

---

## 3. Proposed Specification Changes

### 3.1 `spec/errors.md` §5
Replace the "Locals modified between `setjmp` and `longjmp`" bullet with:

> - **Locals modified between `setjmp` and `longjmp` (C99 §7.13.2.1p3 & §6.7.3p5).**
>   In a function that calls `sj.setjmp`:
>   1. Any non-`JmpBuf` local that is directly assigned (including field/index assignment) on a path after `setjmp` and is **not** address-taken or borrowed (`&`/`^`/`ptr`) is lowered with the C `volatile` qualifier.
>   2. Forming a mutable borrow (`^x`), a raw pointer (`ptr`), or an interior-mutable shared borrow (`&x`) of a local `x` (other than `^jb` for the `setjmp` call itself) in a function that calls `setjmp` is **error E407** whenever `x` is live after `setjmp`. *(Rationale: C99 §7.13.2.1p3 requires `volatile` for automatic objects modified across `longjmp`, while C99 §6.7.3p5 forbids accessing a `volatile` object through a non-`volatile` pointer parameter. Place state mutated by callees across `longjmp` in a struct passed by `^S` parameter from the caller.)*
>   3. A function that calls `setjmp` may not declare owner locals (`own(T)` or `Drop` types) or contain `defer` (**E407**).

---

## 4. Examples

```safec
// Rejected cleanly (E407) instead of silent C99 UB:
fn bad() -> i32 {
    var jb: sj.JmpBuf;
    var count: i32 = 0;
    if unsafe { sj.setjmp(^jb) } == 0 {
        helper(^count, ^jb); // ERROR E407: cannot mutably borrow local `count` across `setjmp`
    }
    return count;
}

// Strictly conforming C99 alternative (caller owns the state outside the setjmp frame):
fn good(count: ^i32) -> i32 {
    var jb: sj.JmpBuf;
    if unsafe { sj.setjmp(^jb) } == 0 {
        helper(count, ^jb);  // OK: `*count` is not an automatic object of `good`'s frame
    }
    return *count;
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Only affects `unsafe` functions calling `std/setjmp.setjmp`. Replaces silent C99 UB with a clear compile-time **E407** diagnostic.
- **Open Question:** Should `const` (non-interior-mutable) locals that are never assigned after `setjmp` still allow `&x` (read-only borrow) across `setjmp`? Yes—since they are never modified between `setjmp` and `longjmp`, C99 §7.13.2.1p3 guarantees their values are preserved without `volatile`.
