# Proposal: Fix Closure Allocation and Lifetime Model

Addresses: `spec/language.md` §4.6, §7.6, §9.5, §11.1, §11.5; `spec/requirements.md` Design Rule 5.

## Problem

§9.5 states that a closure may be stored, passed, and returned, while §9.5 and §11.5 state that closure environment storage is an "implementation detail" exempt from §11.1's explicit-allocation rule.

This contradicts Design Rule 5 ("no hidden allocation", "no garbage collector" unless opted in) and creates a memory-management hole:
- If a closure escapes its defining frame, its environment cannot live on the caller's stack.
- If the compiler heap-allocates the environment implicitly, the spec does not define who frees it or when, leading to either leaks, hidden reference counting, or hidden GC.

## Design Choices

### Choice A: Non-escaping stack closures only (Recommended)
Closures may only be passed down the call stack (e.g., as callback parameters) and may not be returned from their defining function or stored in heap/long-lived aggregates. Environment lives on the defining frame's stack; closure value is a fat pointer `{ fn_ptr, env_ptr }` with a lifetime tied to the defining scope.
- **Pros:** Zero hidden allocation; strictly conforming C99; trivial lowering; preserves Design Rule 5 and §11.1 completely; covers 90% of systems callbacks (`map`, `filter`, `sort`).
- **Cons:** Cannot return a closure or build curried/composed closures that escape (§9.6).

### Choice B: Explicit allocator / owning closure types (`own(Fn)` / `gc(Fn)`)
Distinguish non-escaping borrowed closures (`ref(a, (A) -> R)`) from heap-allocated owning closures (`own((A) -> R)` allocated via an explicit allocator or `gc((A) -> R)` via the GC arena).
- **Pros:** Supports returning and storing closures (§9.6) without hidden allocation; consistent with §11.1 and §10 ownership rules.
- **Cons:** Significantly increases type system complexity (closure types carry ownership/lifetime constructors, drop glue for captured `own(T)` values, and distinct ABI from capture-free function pointers).

### Choice C: Unboxed unique closure types (Rust-style `Fn` traits)
Each closure literal has a unique anonymous struct type holding its captures; callers accept closures via templates/requirements (`where F: Fn(A) -> R`).
- **Pros:** Zero-cost, no heap allocation, can be returned by value (via templates/inlining), strictly conforming C99.
- **Cons:** Requires generic/template functions for every higher-order function; cannot store heterogeneous closures in a single array without trait objects (**TBD**).

## Proposed Resolution

Adopt **Choice A** (with **Choice B** or **Choice C** marked **TBD**):
1. In §9.5, restrict closures to non-escaping values whose lifetime is bounded by the enclosing block (enforced by E014).
2. Remove the exemption from §11.1 in §9.5 and §11.5; state that closure environments are stack-allocated in the defining frame and lowered to a C struct plus function pointer.
3. Mark escaping closure composition and currying (§9.6) as **TBD** in Annex B until owning/allocator-backed closures are specified.