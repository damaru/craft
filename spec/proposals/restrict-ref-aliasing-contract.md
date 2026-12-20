# Proposal: Clarify the C99 `restrict` Aliasing Contract for `ref` Parameters

Status: **Adopted and implemented (ISS-708, M6, 2026-12-20)** — normative contract in `spec/memory.md` §3; verified by `test_lw_restrict.c`.
Target phase: **M6 (`emit-build` — Tier 3, order #9)** — clarifies the C99 `restrict` aliasing/mutation contract alongside M6's C99 codegen emitter.
Amends: `spec/memory.md` §3 (Q201); `spec/language.md` §13.3.

---

## 1. Problem

`spec/memory.md` §3 (Q201) currently states:

> **`restrict` contract (Q201).** The C output carries `restrict` on `mut` parameters and on `ref` and slice parameters of freeze types (`spec/language.md` §13.3). `unsafe` code that builds a `mut` or `ref` from a raw pointer asserts that the object is reachable only through it for the borrow's lifetime; **two such borrows that alias are undefined behaviour in the C output, not only a borrow-checking error.**

This wording has two problems:

1. **Contradicts safe `ref` aliasing:** In safe SafeC, passing the same freeze-typed object to two `ref` parameters (`f(&x, &x)`) is **explicitly allowed** (`spec/borrow-checker.md` §10.4). Under C99 §6.7.3.1p4, two `const T * restrict` parameters **may** alias each other *provided the pointed-to object is never modified during the execution of the function*. Saying "two such borrows that alias are undefined behaviour" misstates both C99 and SafeC's safe semantics.
2. **Hidden UB trap for `unsafe` / global mutation:** Conversely, the real C99 `restrict` UB condition for `ref` parameters is **mutation**, not aliasing: if `unsafe` code (or a raw pointer / `var` global / another thread) mutates an object reachable through a freeze-typed `ref` parameter while that function is executing, the emitted `restrict` qualifier causes C99 UB—even if the `ref` itself was never aliased by another `ref`.

---

## 2. Design

Split the Q201 contract cleanly into the two distinct C99 §6.7.3.1 guarantees:

1. **Exclusive borrows (`mut(a, T)`, `slice_mut(a, T)`):**
   - Lowered to `T * restrict`.
   - **Contract:** For the duration of the call, no other live pointer or borrow (neither `mut`, `ref`, `ptr`, nor global) may read or write any byte of the object except through expressions derived from this parameter.
   - Two aliasing `mut` borrows, or a `mut` aliasing a `ref`, **is** undefined behaviour in C output.

2. **Shared borrows of freeze types (`ref(a, T)`, `[]T`, `str(a)` where `T` contains no interior mutability):**
   - Lowered to `const T * restrict`.
   - **Contract:** Multiple `ref` / slice parameters **may freely alias** one another (including in `unsafe`-constructed `ref`s). However, for the duration of the call, **no byte of the pointed-to object may be modified through any path** (including `unsafe` raw pointers, `var` globals, or other threads).
   - Modifying the object while a freeze-typed `ref` parameter is active is undefined behaviour in C output.

3. **Shared borrows of interior-mutable types (`Cell`, `RefCell`, `Atomic`, `Mutex`, `RwLock`, `Arena`, `Scratch`, or structs containing them):**
   - Never lowered with `restrict` (nor `const` on the pointee), as already required by `spec/memory.md` §2b.

4. **Escape hatch (`--no-restrict` / `--restrict`):**
   - Confirm that `--restrict=off` omits `restrict` on all parameters (already part of the configuration hash in `spec/modules-and-tooling.md` §5) for debugging or integrating with legacy C code that violates freeze-immutability.

---

## 3. Proposed Specification Changes

### 3.1 `spec/memory.md` §3 (Q201)
Replace the current Q201 paragraph with:

> **`restrict` contract (Q201).** When `--restrict` is enabled (the default), the C output emits C99 `restrict` on:
> - `mut(a, T)` and `slice_mut(a, T)` parameters (lowered as `T * restrict`); and
> - `ref(a, T)`, `[]T`, and `str(a)` parameters whose pointee type `T` is a **freeze type** (contains no interior-mutable type from §2b; lowered as `const T * restrict`).
>
> In C99 (§6.7.3.1p4), the resulting aliasing obligations are:
> 1. **For `mut` / `slice_mut`:** The pointed-to bytes must not be read or written during the call through any pointer not derived from that parameter. Constructing aliasing `mut` borrows (or a `mut` aliasing a `ref`) in `unsafe` code is undefined behaviour.
> 2. **For freeze-type `ref` / `[]T` / `str(a)`:** Aliasing with other `ref` / `[]T` / `str(a)` parameters is **defined and valid** (including in `unsafe` code). However, modifying any pointed-to byte during the call through any path (raw `ptr`, `var` global, FFI, or another thread) is undefined behaviour.
> 3. **For non-freeze `ref`:** Neither `const` nor `restrict` is emitted on the pointee.

### 3.2 `spec/language.md` §13.3
Cross-reference the two-part contract above in §13.3 so the FFI and `unsafe` pointer-to-borrow rules state the exact mutation vs. aliasing distinction.

---

## 4. Examples

```safec
// Valid in safe AND unsafe code: both parameters alias, neither mutates `x`.
fn sum_pair(a: &i32, b: &i32) -> i32 {
    return *a + *b;
}

fn caller() -> i32 {
    const x: i32 = 21;
    return sum_pair(&x, &x); // Defined under C99 6.7.3.1p4: `const int32_t * restrict` read-only aliasing
}

// UB in unsafe code: mutating `*p` while `r` is a freeze-type `ref` parameter.
fn bad_unsafe(r: &i32, p: ptr i32) -> i32 {
    unsafe { *p = 99; } // UB if `p == r`: mutates an object accessed via `const int32_t * restrict`
    return *r;
}
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Zero breaking changes to safe code or C99 codegen; fixes a spec misstatement so `unsafe` authors have an accurate soundness contract.
- **Open Question:** None.
