# Proposal: Fix Closure Allocation and Lifetime Model

Status: **Decided (Choice A + Choice B)**
Addresses: `spec/language.md` §4.6, §7.6, §9.5, §9.6, §11.1, §11.5; `spec/requirements.md` Design Rule 5.

## Problem

§9.5 states that a closure may be stored, passed, and returned, while §9.5 and §11.5 state that closure environment storage is an "implementation detail" exempt from §11.1's explicit-allocation rule.

This contradicts Design Rule 5 ("no hidden allocation", "no garbage collector" unless opted in) and creates a memory-management hole:
- If a closure escapes its defining frame, its environment cannot live on the caller's stack.
- If the compiler heap-allocates the environment implicitly, the spec does not define who frees it or when, leading to either leaks, hidden reference counting, or hidden GC.

## Design Choices Considered

### Choice A: Non-escaping stack closures
Closures are fat pointers `{ fn_ptr, env_ptr }` whose environment lives on the defining frame's stack, bounded by a lifetime.
- **Pros:** Zero hidden allocation; strictly conforming C99; trivial lowering; preserves Design Rule 5 and §11.1; works with non-generic higher-order functions.
- **Cons:** Alone, cannot return a closure or store one beyond its defining frame.

### Choice B: Explicit allocator / owning closure types (`own((A) -> R)`, `gc((A) -> R)`)
Escaping closures must explicitly name an allocation mechanism at creation (`alloc_own(...)`, arena, or `gc`).
- **Pros:** Supports returning and storing closures (§9.6) without hidden allocation; consistent with §11.1 and §10 ownership rules.
- **Cons:** Owned closures require a `drop` function pointer in the fat pointer to release captured `own(T)` values; distinct ABI from capture-free function pointers.

### Choice C: Unboxed unique closure types (Rust-style `Fn` traits)
Each closure literal has a unique anonymous struct type; callers accept closures via templates/requirements (`where F: Fn(A) -> R`).
- **Pros:** Zero-cost, no heap allocation, can be returned by value via templates.
- **Cons:** Requires generic/template functions for every higher-order function; cannot store heterogeneous closures in a single array without trait objects (**TBD**).

## Decision: Choice A + Choice B

Combine non-escaping stack closures (Choice A) with explicitly allocated escaping closures (Choice B):

1. **Capture-free function literal** `(A) -> R`: plain C function pointer (`R (*)(A)`). Zero environment, `Copy`, passes directly to C FFI (§4.8).
2. **Non-escaping stack closure**:
   - `ref(a, (A) -> R)` (sugar: `&(A) -> R`) for closures with an immutable environment (shared captures only).
   - `mut(a, (A) -> R)` (sugar: `^(A) -> R`) for closures that mutate captured state (prevents re-entrant aliasing of mutable captures, preserving §10.4).
   - Environment lives on the defining frame's stack. Cannot outlive `a` (enforced by E014). Zero heap allocation.
3. **Escaping owned / GC closure**:
   - `own((A) -> R)` allocated explicitly with `alloc_own((params) -> R => body)`. May be stored and returned; freed via `free(f)` or scope-end drop like any `own(T)`.
   - `gc((A) -> R)` allocated explicitly from the GC arena (when linked).
   - Escaping closures cannot capture local borrows (E014); they capture by value/move.

## Examples

### Non-escaping stack closure (zero allocation)

```
fn apply_all(xs: []i32, f: ^(i32) -> void) -> void {
    for x in xs {
        f(x);
    }
}

fn count_above(xs: []i32, limit: i32) -> i32 {
    var count: i32 = 0;
    // Environment lives on `count_above`'s stack frame.
    // Mutates `count`, so its type is `^(i32) -> void`.
    apply_all(xs, (x: i32) -> void => {
        if x > limit {
            count = count + 1;
        }
    });
    return count;
}

fn bad(limit: i32) -> &(i32) -> bool {
    return (x: i32) -> bool => x > limit; // E014: closure outlives stack frame
}
```

### Escaping owned closure (explicit allocation)

```
fn make_adder(n: i32) -> own((i32) -> i32) {
    // Explicit heap allocation of the closure environment.
    // Captures `n` by value (local borrows are E014).
    return alloc_own((x: i32) -> i32 => x + n);
}

fn main() -> void {
    const add5: own((i32) -> i32) = make_adder(5);
    const y: i32 = add5(10); // 15
    free(add5);              // or dropped automatically at scope end
}
```

## C99 Lowering Notes

- **Stack closure (`&(A) -> R` / `^(A) -> R`):**
  Lowers to a two-pointer struct `{ fn_ptr, env_ptr }` with the environment struct allocated as a local variable in the defining frame:
  ```c
  typedef struct { void (*fn)(void *env, int32_t x); void *env; } closure_mut_i32_void;

  typedef struct { int32_t limit; int32_t *count; } env_count_above_1;
  static void body_count_above_1(void *raw, int32_t x) {
      env_count_above_1 *e = (env_count_above_1 *)raw;
      if (x > e->limit) *(e->count) += 1;
  }
  // At call site:
  env_count_above_1 env = { limit, &count };
  closure_mut_i32_void cb = { body_count_above_1, &env };
  apply_all(xs, cb);
  ```

- **Owned closure (`own((A) -> R)`):**
  Lowers to a three-pointer struct `{ fn_ptr, drop_ptr, env_ptr }`. The `drop` function releases any captured `own(T)` fields in reverse capture order and then calls `free(env)`:
  ```c
  typedef struct {
      int32_t (*fn)(void *env, int32_t x);
      void (*drop)(void *env);
      void *env;
  } closure_own_i32_i32;
  ```
  `free(f)` (or scope-end drop) invokes `f.drop(f.env)`.

## Spec Changes Required

1. **§4.6 & §9.5:** Replace the "implementation detail" storage rule with the three closure forms above (`(A) -> R`, `ref`/`mut` stack closures, and `own`/`gc` allocated closures).
2. **§9.5 & §11.5:** Remove the exemption from §11.1; state that all escaping closures allocate via §11.1 mechanisms.
3. **§9.6:** Specify that returning/composing closures uses `own((A) -> R)` or `gc((A) -> R)`.
4. **§10.4:** Enforce `^(A) -> R` for closures that mutate captured state so mutable environments cannot be aliased or called re-entrantly.