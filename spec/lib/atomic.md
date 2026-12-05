# std/atomic: `Atomic(T)`, `Ordering`, `fence` and `is_lock_free`

- **Date:** 2026-12-05
- **Status:** Specified-anchor. `spec/concurrency.md` §5.3 governs; additions marked **(new)**. Split from `std/sync` (Q170).
- **Tier:** 1 (no OS, no allocator: the thread binding's atomics are plain libsafec C, and a binding without native atomics implements `sc_atomicN_*` with a lock, `concurrency.md` §7.6; under `single` they are plain loads and stores).
- **Anchor:** `spec/concurrency.md` §5.3 (`Atomic(T)`), §5.6 (constant initializers), §7.2 and §7.4 (the `sc_atomicN_*` binding operations, Q132); `spec/language.md` §6.4 (globals), §7.2 (interior mutability, Q162), Annex A Q143, Q144, Q155, Q162, Q170.
- **Depends on:** nothing (the prelude `Send`, `Sync`, `AtomicValue`). Using it links the thread binding; `single` is always available.
- **Replaces:** `<stdatomic.h>` (`atomic_load`, `atomic_exchange`, `atomic_compare_exchange_strong`, `atomic_fetch_*`, `atomic_is_lock_free`, `atomic_thread_fence`, `memory_order`).

## 1. Purpose and scope

Atomic cells for `bool` and the integer types, with explicit C11 memory orderings. They are the building block of `Arc` (`std/rc`), of lock-free counters and flags, and of global state in a top-level `const` (`language.md` §6.4). They live below `std/sync` so that Tier 1 and Tier 2 modules (`std/rc`, `std/log`, `std/net`) can use them without depending on the locks and channels of `std/sync`, Tier 2.

Also provided (Q182): the thread fence `fence(ord)` and the integer operations `fetch_min` and `fetch_max`. Not provided: atomics of pointers, floats or structs (deferred, L-atomic-2), weak compare-exchange. `Mutex`, `RwLock`, `Condvar`, `Channel` and `select` are `std/sync`.

## 2. Import

```
use atomic = include(std/atomic.sc);
include(std/atomic.sc);            // Atomic, Ordering, fence
```

After the import: `atomic.Atomic`, `atomic.Ordering`, `atomic.fence`. `std/sync` imports this module but does not re-export it, so a unit that names `Atomic` imports `std/atomic` itself.

## 3. Types

```
pub struct Atomic(T: type) { /* private: sc_atomicN_t cell, N = width of T */ }
pub enum Ordering { Relaxed, Acquire, Release, AcqRel, SeqCst }
```

| Property | `Atomic(T)` | `Ordering` |
|---|---|---|
| `Copy` | no | yes |
| `Zeroable` | yes (an all-zero cell holds 0; a `Drop`-free type) | yes (`Relaxed`) |
| `Drop` | no | no |
| `Send` / `Sync` | always (`unsafe satisfy`, below) | yes (plain enum) |
| GC-carrying | no (integers only) | no |
| Variance | invariant in `T` (interior mutability, `borrow-checker.md` §10.6) | n/a |
| C layout | `sc_atomic8/16/32/64_t` | `int` constants `SC_RELAXED` ... `SC_SEQ_CST`, numbered like the variants |

`Atomic(T)` is on the closed interior-mutability list (`language.md` §7.2, Q162): its place is written through `self: ref`, so a place of this type is never a C `const`-defined object, and a top-level `const` of this type needs `Sync` (`language.md` §6.4), which it provides.

## 4. Requirements and satisfactions

- `std/atomic` declares no requirement.
- `Atomic(T)` is allowed only for `T` with a satisfaction of the prelude requirement `AtomicValue(T)`, which only libsafec satisfies: `bool`, `i8`..`i64`, `u8`..`u64`, `usize`, `isize` and the integer `c_*` types (`concurrency.md` §5.3). Any other `T` is E505.
- `unsafe satisfy(T: type) Send(Atomic(T)) where AtomicValue(T) { }` and the same for `Sync` (`concurrency.md` §3 "Who may satisfy them").
- `Atomic.new` is a **constant constructor** known to the compiler by name, with this unit as its home (Q170, `concurrency.md` §5.6): `Atomic.new(c)` is a compile-time constant expression when `c` is one, so it can initialise a top-level `const`.

## 5. Semantics

- **Cancellation and blocking.** Every `Atomic` operation is not a cancellation point, never observes cancellation, never deadlocks and never blocks beyond the brief wait on a binding-internal lock when `is_lock_free()` is false.
- **No allocation.** Atomics are inline.
- **Memory ordering.** Operations use the stated `Ordering`. Lock acquire and release synchronisation of `std/sync` is separate.
- **Receivers** are shared borrows (`self: ref(Atomic(T))`): a cell is shared between tasks by `ref(s, ...)` captures of a `scope` (`concurrency.md` §3).

## 6. Functions and methods

```
pub fn Atomic(T: type).new(val: T) -> Atomic(T);                                           // constant constructor
pub fn Atomic(T: type).is_lock_free() -> bool;                                             // anchor writes Atomic.is_lock_free(T)
pub fn Atomic(T: type).load(self: ref(Atomic(T)), ord: Ordering) -> T;
pub fn Atomic(T: type).store(self: ref(Atomic(T)), val: T, ord: Ordering);
pub fn Atomic(T: type).swap(self: ref(Atomic(T)), val: T, ord: Ordering) -> T;
pub fn Atomic(T: type).cas(self: ref(Atomic(T)), expected: T, desired: T, ok_ord: Ordering, fail_ord: Ordering) -> Result(T, T);
// integer T only:
pub fn Atomic(T: type).fetch_add(self: ref(Atomic(T)), delta: T, ord: Ordering) -> T;
pub fn Atomic(T: type).fetch_sub(self: ref(Atomic(T)), delta: T, ord: Ordering) -> T;
pub fn Atomic(T: type).fetch_and(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T;     // also bool (logical)
pub fn Atomic(T: type).fetch_or(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T;      // also bool
pub fn Atomic(T: type).fetch_xor(self: ref(Atomic(T)), mask: T, ord: Ordering) -> T;     // also bool
pub fn Atomic(T: type).fetch_min(self: ref(Atomic(T)), val: T, ord: Ordering) -> T;     // (new, Q182) library CAS loop
pub fn Atomic(T: type).fetch_max(self: ref(Atomic(T)), val: T, ord: Ordering) -> T;     // (new, Q182) library CAS loop
// bool only:
pub fn Atomic(T: type).fetch_not(self: ref(Atomic(T)), ord: Ordering) -> T;

pub fn fence(ord: Ordering);                                                               // (new, Q182) binding op sc_atomic_fence
```

- `new` moves `val` into a cell; O(1), no allocation.
- `load` returns the current value; `store` sets it; `swap` sets it and returns the previous value; every `fetch_*` returns the **previous** value. `cas` (compare-and-swap, strong): if the cell equals `expected` it becomes `desired` and the result is `Ok(previous)` (equal to `expected`); otherwise the cell is unchanged and the result is `Err(current)`. This reading of `Result(T, T)` is the C11 `compare_exchange` result mapped to `Ok`/`Err` (Q162, L-atomic-1).
- `fetch_add` and `fetch_sub` wrap modulo 2^n (`language.md` §4.1). Signed values are converted to the unsigned bit pattern by the two's-complement rule and back (`concurrency.md` §7.4). `Atomic(bool)` uses 8-bit storage holding 0 or 1; `fetch_not` is `fetch_xor` with 1.
- Calling an operation not listed for `T` (for example `fetch_add` on `Atomic(bool)`) is an error: the method does not exist for that `T` (`language.md` §6.7).
- **Ordering rules (as C11):** `load` accepts `Relaxed`, `Acquire`, `SeqCst`; `store` accepts `Relaxed`, `Release`, `SeqCst`; `cas`'s `fail_ord` may not be `Release` or `AcqRel` and may not be stronger than `ok_ord`. A constant ordering that breaks a rule is E318; a run-time ordering value that breaks it traps (`invalid memory ordering`).
- **`fetch_min` and `fetch_max` (Q182)**, integer `T` only, set the cell to the lesser or greater of its value and `val` (compared as `T`, so signed types compare as signed) and return the **previous** value. They are not binding operations: the library implements each as a CAS loop over `cas` (read with `Relaxed`, then `cas(cur, new, ord, Relaxed)` until it succeeds, skipping the `cas` when the cell already holds the result), so the ABI gains no `sc_atomicN_fetch_min`. `ord` is the success ordering, so it follows the `cas` rules (a `Relaxed` failure ordering is never stronger); `Release` and `AcqRel` are valid, `fetch_*` accept every ordering. The loop is lock-free exactly when `cas` is.
- **`fence(ord)` (Q182)** is a thread fence of ordering `ord` (C11 `atomic_thread_fence`): `Acquire`, `Release`, `AcqRel` and `SeqCst` order the calling task's memory operations around it, `Relaxed` is a no-op. It is not a cancellation point, never blocks, and lowers to `sc_atomic_fence(int ord)` of ABI 1 (`bindings.md` §2.4); under `single` it does nothing. It is a free function of the module, not a method of `Atomic`.
- `is_lock_free()` is true when operations of this width use lock-free hardware atomics; when false an operation may wait briefly on a binding-internal lock. It lowers to `sc_atomicN_is_lock_free()`. O(1).
- **`HAS_LOCK_FREE_ATOMIC64` (Q170).** The capability constant `target.HAS_LOCK_FREE_ATOMIC64` (`SC_HAS_LOCK_FREE_ATOMIC64` of the thread binding) is true when the 64-bit operations are lock-free. It is **information only**: nothing is gated on it, `Atomic(u64)` always exists, and a program that wants a lock-free 64-bit counter can test it with `when` and fall back. `Arc`'s counts are `Atomic(usize)` and are not affected by it.

### Constant initializers (anchor, restated)

`Atomic.new(c)` is a compile-time constant expression when `c` is one (`concurrency.md` §5.6, `language.md` §6.4, Q53, Q125):

```
const HITS: Atomic(u64) = Atomic.new(0);
```

The lowering is a C99 static initializer through the binding's `SC_ATOMIC<N>_INIT(v)` macro, so no code runs before `main`. An `Atomic` `const` lives in static storage as a non-const C static (it is interior-mutable). `Mutex.new`, `RwLock.new` and `Condvar.new`, the other constant constructors, are in `std/sync`.

## 7. Errors

- The module declares no error type and no operation returns a failure except `cas`'s `Err(current)`, which is a value, not an error.
- Diagnostics: E505 (`Atomic(T)` of an unsupported `T`); E318 (constant ordering misuse); E401 (use of a top-level `var` instead of a `const` primitive).
- Traps: invalid run-time memory ordering.

## 8. Safety

- The `unsafe` surface is the module's internals: calls into the thread binding with pointers to the inline cell, and the `unsafe satisfy Send/Sync` lines. Public API is safe.
- Invariants: the all-zero storage of the cell is a valid initial value (0, `concurrency.md` §7.2); the binding serialises or atomically performs every operation.

## 9. C lowering and platform

- `Atomic(T)` embeds the binding's opaque storage `sc_atomic8_t`, `sc_atomic16_t`, `sc_atomic32_t` or `sc_atomic64_t` by the width of `T` (`concurrency.md` §7.2). Generated code never includes `<stdatomic.h>`; every operation is a call of `safec_thread.h` (`sc_atomicN_load`, `_store`, `_swap`, `_cas`, `_fetch_*`, `_is_lock_free`, and `sc_atomic_fence`), whose ABI is checked at link time (`sc_thread_abi_1`, E406).
- Bindings: `c11`, `posix`, `single` (`--thread-binding=`, `concurrency.md` §7.6). `c11` uses `<stdatomic.h>` inside the binding; `posix` uses the platform's atomic instructions where it has them and a lock otherwise (`is_lock_free` returns 0); `single` uses plain loads and stores (lock-free). A binding without native atomics implements `sc_atomicN_*` with a lock, so the module is always available.
- An implementation option may emit C11 atomics inline instead of binding calls; that output is C11, outside design rule 5, and the build report says so (`concurrency.md` §1).
- Interpreter (dynamic files): the cooperative scheduler keeps the semantics (`concurrency.md` §7.5).
- Freestanding targets: available through the `single` binding.

## 10. Examples

```
include(std/atomic.sc);

const HITS: Atomic(u64) = Atomic.new(0);

fn count() -> u64 {
    HITS.fetch_add(1, Ordering.Relaxed);
    return HITS.load(Ordering.Acquire);
}

fn claim(flag: ref(Atomic(bool))) -> bool {
    match flag.cas(false, true, Ordering.AcqRel, Ordering.Acquire) {
        Ok(_) => { return true; }          // the one winner
        Err(_) => { return false; }
    }
}
```

## 11. Open questions

1. **L-atomic-1: `cas` result and weak form** (was L-sync-3). **Resolved (Q162):** `Ok(previous)` on success (equal to `expected`), `Err(actual)` on failure; no weak form in v1; orderings follow `concurrency.md` §5.3.
2. **L-atomic-2: missing operations.** `fetch_min`/`fetch_max`, atomic fences, `Atomic` of pointers and floats (was part of L-sync-6). Recommended: add `fetch_min`/`fetch_max` and a fence when a user needs them; pointers and floats need a design for `AtomicValue`. **Resolved (Q182):** `fetch_min`/`fetch_max` are library CAS loops and `fence(ord)` is a new ABI 1 operation `sc_atomic_fence` (§6). **Float atomics are deferred**: bit-casting over `Atomic(u32)`/`Atomic(u64)` would give only `load`/`store`/`swap`/`cas` on bit patterns (a float `cas` compares bits, so NaN and `-0.0` behave unlike `==`), and `fetch_add` would need a CAS loop and a separate rounding story, so it is not trivial. **Pointer atomics are deferred** (they need `AtomicValue(ptr(T))`, a width that depends on the target, and a design for provenance in a GC-free language).
3. **L-atomic-3: tier of the module** (was L-mem-2, L-sync-2). **Resolved (Q170):** `Atomic` and `Ordering` are a Tier 1 module of their own, always available (lock fallback in the binding, plain loads and stores under `single`), so `std/rc` and the Tier 2 collections no longer depend on the Tier 2 `std/sync`.
