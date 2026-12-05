# std/mem: arenas, reference-counted pointers and slice memory helpers

Date: 2026-12-05
Status: Specified-anchor
Tier: 1 (catalogue, `spec/stdlib.md` §2); see L-mem-1, the module allocates
Anchor: `spec/memory.md` §1 (arenas), §2 (`Rc`/`Arc`), §2a (container storage rules); `spec/language.md` §11.3, §9.8, §11.4; `spec/borrow-checker.md` §10.10
Depends on: `std/sync` (`Atomic(u64)` inside `Arc`, L-mem-2), `std/error` (`Error(AllocErr)`)
Replaces: `<stdlib.h>` (`malloc` pools, ad-hoc reference counts), `<string.h>` (`memcpy`, `memmove`, `memset`)

## Purpose and scope

`std/mem` holds the library types that give shared or bulk ownership without a garbage collector (`spec/memory.md` §1, §2) and the safe bulk-memory operations on slices that replace `memcpy`/`memmove`/`memset`.

- `Arena`: a bump allocator whose allocations are freed together.
- `Rc(T)`, `Arc(T)`: single-threaded and atomic reference-counted pointers.
- (new) `copy`, `copy_within`, `fill`, `zero`: slice helpers (`spec/stdlib.md` §2 lists them as key contents).
- (new) `AllocErr`: the one error value of a fallible allocation, used by the `try_*` operations of `std/vec`, `std/str` and `std/map` (moved here from `std/vec` by the consistency pass; L-mem-10).

It deliberately does not contain the ownership builtins `swap`, `replace`, `take`, `unbox`, `drop`, `free`, the allocation builtins `box`, `box_zeroed`, `try_box`, `try_box_zeroed` (Q165) or the `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box` functions (Q166): they are prelude names (`spec/language.md` §13.1, `spec/modules-and-tooling.md` §2) and are not redeclared. It does not contain `Vec(T)` or `Map(K, V)` (`std/vec`, `std/map`), the cells (`std/cell`), or `Mutex`/`Atomic` (`std/sync`). Garbage-collected memory is the prelude's `gc(T)` (`spec/language.md` §11.4).

## Import

```
use mem = include(std/mem.sc);
```

After the import the qualifier `mem` gives `mem.Arena`, `mem.Rc`, `mem.Arc`, `mem.AllocErr`, `mem.copy`, `mem.copy_within`, `mem.fill`, `mem.zero`. `include(std/mem.sc);` brings the same names in unqualified.

## Types

All three types are library types built with `unsafe` (`spec/memory.md` §2).

```
pub struct Arena { /* private: chunk list, bump pointer, used, capacity */ }
pub struct Rc(T: type)  { /* private: ptr(RcBox(T)) */ }
pub struct Arc(T: type) { /* private: ptr(ArcBox(T)); the count is Atomic(u64) */ }
pub struct AllocErr { requested: usize }                                     // (new) failed allocation of `requested` bytes
pub fn AllocErr.requested(self: AllocErr) -> usize;                           // (new)
```

`AllocErr` is a plain struct: `Copy`, `Zeroable`, `Send`, `Sync`, not an owner, not GC-carrying, C layout `struct { size_t requested; }`. Its field is private so that only the allocating modules build it; `requested` is the byte count of the request that failed, `SIZE_MAX` when the size computation overflowed. It satisfies `Error` (written here, `message` returns `"out of memory"`, a `str(static)`). The prelude `try_box` and `gc.try_new` return the value back in `Err` and `try_box_zeroed` returns `None`, not an `AllocErr` (`language.md` §11.2), and the `try_*` operations of `Arena`, `Rc` and `Arc` below return the value back in `Err`: those are the `T`-preserving convention, while `AllocErr` is for operations that have no value to hand back (`Vec.try_reserve`, `Map.try_with_capacity`).

| Property | `Arena` | `Rc(T)` | `Arc(T)` |
|---|---|---|---|
| Owner, needs a drop | yes, `Drop` (§1) | yes, `Drop` (§2) | yes, `Drop` (§2) |
| `Copy` | no | no: no hidden count increments (design rule 2); use `clone` | no |
| `Zeroable` | no (a `Drop` type, `language.md` §9.8) | no | no |
| `Send` | no (new, structural: holds raw pointers; no `unsafe satisfy`, L-mem-5) | no (§2) | when `T: Send` and `T: Sync` (§2) |
| `Sync` | no (new, as `Send`) | no (§2) | when `T: Send` and `T: Sync` (§2) |
| GC-carrying | never; rejects GC-carrying elements (E013, §1) | when `T` is GC-carrying; the box then lives in traced storage (§2, `language.md` §11.4) | as `Rc(T)` |
| Variance in `T` | n/a | invariant (new, conservative: a `ptr` inside, `spec/generics.md` §2) | invariant (new) |
| C layout | struct of pointers and sizes | struct holding one pointer | as `Rc(T)` |

- `Rc(T)` and `Arc(T)` of a `T` that needs a drop need a drop themselves; dropping the last handle drops `T` (its own `drop`, then its fields in reverse order, `language.md` §9.8) and frees the allocation.
- `Arena`, `Rc(T)` and `Arc(T)` cannot be the pointee of a `gc` handle, an arena element or a union field: each needs a drop (E013, E320, `generics.md` §3).
- `void` as `T` is E319.

## Requirements

The module declares no requirement. It provides these satisfactions, all written in the unit that declares the type (`spec/rules.md` H.3):

- `Drop(Arena)`, `Drop(Rc(T))`, `Drop(Arc(T))`. Their `drop` bodies use `unsafe`; they run exactly as in §1 and §2 below and are never called by name.
- `unsafe satisfy(T: type) Send(Arc(T)) where Send(T), Sync(T) { }` and `unsafe satisfy(T: type) Sync(Arc(T)) where Send(T), Sync(T) { }` (`spec/concurrency.md` §3 "Who may satisfy them"; the anchor states `Arc(T)` is `Send` and `Sync` when `T: Send + Sync`).
- `Error(AllocErr)` (`message` returns `"out of memory"`), written here (place 2: the head type is declared in this unit).
- There is no `Send`/`Sync` satisfaction for `Rc(T)` and none for `Arena`, so both are neither (concurrency.md §3 table lists `Rc(T)`: not `Send`, not `Sync`).

## Functions and methods

### Arena (`memory.md` §1, `language.md` §11.3)

Compile-time parameters (`T: type`, `a: lifetime`) come first (`spec/grammar.md` §2.3). In a method call they are inferred (`ar.alloc(v)`), except that `alloc_slice` names its element type (`ar.alloc_slice(u8, 64)`).

```
pub fn Arena.new(cap: usize) -> Arena;
pub fn Arena.alloc(T: type, a: lifetime, self: ref(a, Arena), val: T) -> mut(a, T);
pub fn Arena.alloc_slice(T: type, a: lifetime, self: ref(a, Arena), n: usize) -> slice_mut(a, T)
    where Zeroable(T);
pub fn Arena.reset(self: ^Arena);
```

- `Arena.new(cap)`: creates an arena whose first backing chunk holds at least `cap` bytes (anchor: "allocates a backing buffer, or grows in chunks"). `cap == 0` is allowed. Allocates (explicit allocation, `language.md` §11.2); an allocation failure traps (new). O(1) apart from the allocation.
- `alloc(val)`: moves `val` into the arena and returns an exclusive borrow of it with the arena's borrow lifetime `a` (the receiver is `ref(a, Arena)`, so `a` ends before the arena can be reset, moved or dropped). Amortised O(1); a new chunk is allocated when the current one is full, and a failure to do so traps (new). Existing allocations are never moved by chunk growth (new), so a `mut(a, T)` is never invalidated and no E015 applies.
- `alloc_slice(T, n)`: allocates `n` elements, every byte zero, as `slice_mut(a, T)` (Q162, L-mem-3). `n == 0` returns an empty slice and consumes no arena space (new). Cost O(n) for the zeroing, since a reused arena (after `reset`) is not pre-zeroed (new). Requires `Zeroable(T)` (`language.md` §6.1).
- `reset()`: reclaims every allocation in O(1) without running element drops. It takes `^Arena`, so the borrow checker rejects it while any arena borrow is live (E001, `borrow-checker.md` §10.4, §10.10). Chunks may be retained for reuse or released; which is unspecified (new).
- **Element restrictions, checked at the call.** `alloc` and `alloc_slice` reject:
  - a `T` that needs a drop (`own(T)` or a `Drop` type at any depth) with **E320**. This is the §9.8 *needs a drop* predicate (Q75); no `NoDrop` requirement exists. Note that `Zeroable(T)` does not exclude it: `Option(own(U))` is `Zeroable` and needs a drop. In a generic body an abstract `T` counts as needing a drop, so a generic caller needs `where Copy(T)` for `alloc` and `where Copy(T), Zeroable(T)` for `alloc_slice`;
  - a `T` that contains `gc(U)` (including `Dyn`) with **E013**: the arena buffer is not traced by the collector (`language.md` §11.4).
- **Alignment (new).** Each allocation is aligned for `T`; the bump pointer is rounded up using `alignof(T)` and the allocation size is `sizeof(T)` (language forms, `language.md` §7.1, Q146; in the generic body of `alloc` they are run-time uses, lowered per instantiation to C `sizeof` and to the libsafec macro `SC_ALIGNOF(T)`, which is the C99 idiom `offsetof(struct { char c; T t; }, t)` since C99 has no `alignof`). A `T` whose alignment exceeds the chunk alignment (the largest standard alignment, `memory.md` §3) is rejected at compile time (L-mem-6).
- **Drop of `Arena`.** Dropping an `Arena` at scope exit frees all chunks; it requires that no arena borrow is live. A borrow used after the arena is destroyed is E011 (`language.md` §11.3); where the arena is dropped or moved while a borrow still has a later use, the checker may equivalently report E017 (L-mem-4).
- An object cannot be freed on its own inside an arena (`language.md` §11.3): `free(p)` on a `mut(a, T)` is an error (E012).

(new) Observers and fallible forms, following the `try_box*` convention of `language.md` §11.2:

```
pub fn Arena.try_alloc(T: type, a: lifetime, self: ref(a, Arena), val: T) -> Result(mut(a, T), T);
pub fn Arena.try_alloc_slice(T: type, a: lifetime, self: ref(a, Arena), n: usize) -> Option(slice_mut(a, T))
    where Zeroable(T);
pub fn Arena.used(self: &Arena) -> usize;       // bytes handed out since new/reset, including padding
pub fn Arena.capacity(self: &Arena) -> usize;   // total bytes of all chunks
```

`try_alloc` returns the value back in `Err` on failure, so no owner is lost; the element restrictions above (E320, E013) apply unchanged. `used` and `capacity` are O(1). Both observers read state that `alloc` mutates through a shared borrow, so they must not appear in `requires`/`ensures` (L-mem-7).

### Rc and Arc (`memory.md` §2)

```
pub fn Rc(T: type).get(a: lifetime, self: ref(a, Rc(T))) -> ref(a, T);
pub fn Arc(T: type).get(a: lifetime, self: ref(a, Arc(T))) -> ref(a, T);
```

- `Arena`, `Rc(T)` and `Arc(T)` are on the closed interior-mutability list (`language.md` §7.2, Q162): the arena cursor and the reference count are written through `self: ref`, so their places are never C `const`-defined objects, `strong_count()` is impure and may not appear in `requires`/`ensures` (E513), and the count lives in the heap box (no constant constructors).
- `get` is the only access to the shared value (`memory.md` §2). **`Rc` and `Arc` do not satisfy `Deref` (the rule, in this one place).** A type that satisfies `Deref` may not declare `self` methods (E321, Q155), and `Rc`/`Arc` declare `get`, `clone`, `strong_count`, `ptr_eq` and `try_unwrap` as `self` methods, so they stay methods and the handle has no `Deref`. The reason is visibility: counted access stays explicit, like `unbox` for an owner. Writing `r.get()` marks every read through a reference-counted handle, and the lifetime of the resulting `ref(a, T)` is the borrow of the handle `r`. Consequently the forms `*r`, `&r` as a borrow of `T`, `r.field`, `r[i]` and a method call that falls through to `T` are errors for a handle `r`; write `r.get().field`, `r.get()[i]`. Everything else in the library follows this: no other file derefs an `Rc` or `Arc` implicitly. The handle cannot be dropped, moved or reassigned while a borrow from `get` is live (`borrow-checker.md` §10.4). There is no `mut(_, T)` access; shared mutation goes through `Mutex(T)` (`std/sync`), or a cell (`std/cell`) inside the `Rc`, as in `Rc(RefCell(T))` (`r.get().borrow_mut()`). O(1), no allocation, no trap.
- Explicit cloning: `r.clone()` is the only way to take a new reference. The anchor names `clone` without a signature (see (new) below).
- Dropping a handle decrements the count; dropping the last handle drops `T` and frees the allocation.
- GC-carrying payload: the count box of an `Rc(T)`/`Arc(T)` of a GC-carrying `T` is allocated from the GC binding's traced storage and released through it (`language.md` §11.4, `memory.md` §2).

(new) The rest of the operations; the anchor fixes none of them:

```
pub fn Rc(T: type).new(v: T) -> Rc(T);
pub fn Rc(T: type).try_new(v: T) -> Result(Rc(T), T);
pub fn Rc(T: type).clone(self: &Rc(T)) -> Rc(T);
pub fn Rc(T: type).strong_count(self: &Rc(T)) -> usize;
pub fn Rc(T: type).ptr_eq(self: &Rc(T), other: &Rc(T)) -> bool;
pub fn Rc(T: type).try_unwrap(self: Rc(T)) -> Result(T, Rc(T));

pub fn Arc(T: type).new(v: T) -> Arc(T);
pub fn Arc(T: type).try_new(v: T) -> Result(Arc(T), T);
pub fn Arc(T: type).clone(self: &Arc(T)) -> Arc(T);
pub fn Arc(T: type).strong_count(self: &Arc(T)) -> usize;
pub fn Arc(T: type).ptr_eq(self: &Arc(T), other: &Arc(T)) -> bool;
pub fn Arc(T: type).try_unwrap(self: Arc(T)) -> Result(T, Arc(T));
```

- `new(v)`: allocates one box holding the count (initially 1) and `v` with `box` semantics (`language.md` §11.2); allocation failure traps. `try_new` returns `Err(v)` instead. Allocates; O(1).
- `clone`: increments the count and returns a second handle to the same box. `Rc` uses a plain counter, `Arc` an atomic one (`Atomic(u64)`; increment relaxed, decrement release with an acquire fence before dropping `T`). A count overflow traps (new). O(1), no allocation. `clone` is an inherent method; there is no prelude `Clone` requirement (L-mem-8).
- `strong_count`: the current count. For `Arc` the value may be stale under concurrency; it is for diagnostics, not synchronisation. `ptr_eq`: address identity of the two boxes.
- `try_unwrap(self)`: when the count is 1, moves `T` out and frees the box (the `unbox` rule, `generics.md` §6) returning `Ok(v)`; otherwise returns `Err(self)` unchanged. It consumes the handle and does not drop `T`. There is no `get_mut` or `make_mut`: the anchor gives no exclusive access.
- No weak references exist, so a cycle of handles is never freed (L-mem-9).

### Slice helpers (new)

`std/mem` functions on slices. They are safe and bounds-checked; the borrow rules make `dst` (exclusive) and `src` (shared) disjoint, so `copy` never has overlapping operands.

```
pub fn copy(T: type, dst: ^[]T, src: []T) where Copy(T)
    requires(dst.len == src.len);
pub fn copy_within(T: type, s: ^[]T, src_lo: usize, src_hi: usize, dst_lo: usize) where Copy(T)
    requires(src_lo <= src_hi && src_hi <= s.len && dst_lo <= s.len - (src_hi - src_lo));
pub fn fill(T: type, dst: ^[]T, v: T) where Copy(T);
pub fn zero(T: type, dst: ^[]T) where Copy(T), Zeroable(T);
```

- `copy`: copies `src.len` elements; replaces `memcpy`. A length mismatch is a failed `requires` (trap unless discharged statically, `language.md` §9.9). O(n).
- `copy_within`: copies the range `[src_lo, src_hi)` to start at `dst_lo` within one slice; the ranges may overlap and the result is as if copied through a temporary; replaces `memmove`. A violated `requires` traps. O(n).
- `fill`: sets every element to `v`; replaces `memset` for non-byte types. O(n).
- `zero`: sets every element to the all-zero value (`Zeroable`, `language.md` §6.1); replaces `memset(p, 0, n)`.
- All four require `Copy(T)`: they overwrite elements without dropping them (and `copy` duplicates them), which is sound only when no element needs a drop. `Zeroable` alone is insufficient (`Option(own(U))`).
- None allocates, none returns a value, none is a cancellation point.

## Errors

- The module defines no error type. Failures are traps (`language.md` §14.4): allocation failure of `Arena.new`/`alloc` chunks/`Rc.new`/`Arc.new`, count overflow, failed `requires` of the slice helpers. The `try_*` forms return the value or `None` instead of aborting.
- Diagnostics raised by misuse: **E320** (arena element needs a drop), **E013** (GC-carrying arena element; `Rc`/`Arc`/`Arena` inside `gc(T)`), **E001** (`reset` or `drop` of an arena with a live borrow; a borrow of an `Rc` handle outliving or conflicting with it), **E011** (arena borrow used after the arena is destroyed), **E012** (`free` on an arena allocation), **E304** (an `Rc(T)` or an `Arc(T)` with non-`Send`/`Sync` `T` moved into a task), **E505** (a missing `Copy`/`Zeroable` satisfaction for the slice helpers, `Zeroable` for `alloc_slice`), **E319** (`void` payload).

## Safety

- `unsafe` surface: chunk and box management, the counter updates, pointer-to-borrow conversions in `get`/`alloc`, the `drop` bodies, and the `unsafe satisfy Send/Sync` for `Arc(T)`. None is visible in the signatures.
- Invariants the safe API relies on: every arena allocation is aligned, disjoint from every other, and lives until `reset`/drop; no allocation in an arena needs a drop or holds `gc` (so skipping element drops on `reset` is sound and the collector never misses a root); a box lives while its count is positive; `T` is dropped exactly once, by the holder of the last handle; the count never wraps (traps first); `get` returns only shared borrows.
- The `Arc` claim: `T: Send + Sync` suffices because `Arc` hands out only `ref(_, T)` and moves `T` out only in `try_unwrap`, which is sequenced by the count reaching 1.
- Cells inside an `Rc` keep the single-thread restriction: `Rc(Cell(T))` is not `Send` because `Rc` is not.

## C lowering and platform

- `Arena` lowers to a struct holding a pointer to a chunk list, a bump pointer, and the used/capacity counters; chunks come from C99 `calloc`/`free` (`language.md` §11.2). `Rc`/`Arc` box allocation uses `calloc`/`free`, or the GC binding's traced uncollected allocation and release for a GC-carrying `T` (`GC_MALLOC_UNCOLLECTABLE`, `GC_FREE`, `language.md` §11.4). The arena runtime is C99 code in `libsafec`; only programs that name it link it (`language.md` §11.3).
- `Arc` counters use the `std/sync` atomic lowering (C11 `<stdatomic.h>` or a platform intrinsic through the platform layer, `language.md` §0.3); a target without atomics cannot use `Arc` (L-mem-2).
- `copy` lowers to `memcpy`, `copy_within` to `memmove`, `zero` to `memset(p, 0, n * sizeof(T))`, `fill` to a loop (or `memset` for one-byte `T`). `zero` is valid for every `Zeroable` `T` by the definition of `Zeroable` (all-zero bit pattern is a valid value, §6.1), the same property `calloc` lowering relies on.
- Freestanding targets (no heap): `Arena`, `Rc` and `Arc` need an allocator and are unavailable; the slice helpers have no dependency and are available (L-mem-1).
- `memory.md` §2a (container storage) is not implemented here: `Vec`/`Map` follow it in their own modules. The rule that carries over: storage of a GC-carrying element type comes from traced storage, and element drops follow the order of `borrow-checker.md` §10.3.

## Examples

```
use mem = include(std/mem.sc);

struct Node { val: i32, next: ptr(Node) }

fn build() -> i32 {
    var ar = mem.Arena.new(4096);
    var a = ar.alloc(Node { val: 1, next: null });       // mut(a, Node), tied to &ar
    var buf = ar.alloc_slice(u8, 256);                  // zeroed slice_mut
    a.val = a.val + 1;
    buf[0] = 7;
    // ar.reset();   // E001 while a or buf is still used below
    return a.val + (buf[0] as i32);
}                                                         // ar dropped: chunks freed
```

```
fn share() {
    const r: mem.Rc(i32) = mem.Rc(i32).new(5);
    const r2 = r.clone();                  // explicit; count is 2
    const v = r.get();                     // ref(a, i32) tied to r
    // drop(r);                            // E001 while v is live
}                                          // r2 then r dropped; last drop frees the box
```

```
fn zero_tail(buf: ^[]u8) {
    mem.zero(u8, ^buf[8..]);               // exclusive range slice of the tail
    mem.copy_within(u8, buf, 0, 4, 4);     // overlapping move inside one slice
}
```

## Open questions

- **L-mem-1** Tier: the catalogue puts `std/mem` in Tier 1 ("no dynamic allocator required", `stdlib.md` §1), but `Arena`, `Rc`, `Arc` allocate. Options: (a) move the three types to Tier 2 and keep the slice helpers in Tier 1; (b) keep Tier 1 and add an `Arena` over a caller buffer. Recommend (a); revisit (b) for kernels.
- **L-mem-2** `Arc` uses `Atomic(u64)` (`memory.md` §2), which belongs to `std/sync` (Tier 3, `stdlib.md` §4). A Tier 1/2 module then depends on a Tier 3 one. Options: split `Atomic` into a lower tier, or place `Arc` in `std/sync`. Recommend moving `Atomic` to a Tier 1 `std/atomic` or documenting `Arc` as available wherever atomics are.
- **L-mem-3** **Resolved (Q162):** the `alloc_slice` result is `slice_mut(a, T)`; `memory.md` §1 is updated.
- **L-mem-4** **Resolved (Q162):** a borrow into a destroyed `Arena` is E011; E017 is the "stored a borrow it may not keep" family.
- **L-mem-5** `Arena`'s `Send`/`Sync` are unstated. This file makes it neither (structural, raw pointers). Options: add `unsafe satisfy Send(Arena)` (moving an arena to another task is sound since `Arena` only holds non-`gc`, non-`Drop` data); never `Sync`, because `alloc` mutates through `ref`. Recommend `Send` yes, `Sync` no.
- **L-mem-6** Over-aligned `T` (alignment above the largest standard alignment, `memory.md` §3) in an arena: reject (as written), or pull aligned chunks through the platform layer. Recommend reject until a target needs it.
- **L-mem-7** **Resolved (Q162):** `Arena` (and `Rc`, `Arc`) are on the closed interior-mutability list of `language.md` §7.2; an `Arena` place is interior-mutable (E513/E503, no C `const` object).
- **L-mem-8** No prelude `Clone` requirement exists, so `clone` is an inherent method of `Rc`/`Arc` only. Recommend leaving it inherent; a generic `where Clone(T)` is a separate proposal.
- **L-mem-10** Home of `AllocErr` (was L-vec-7, L-str-8). Resolved in consistency pass: declared here, imported by `std/vec`, `std/str`, `std/map`. Cost: this module depends on `std/sync` (L-mem-2) and `std/error` (L-error-1), so a tier-2 module importing `AllocErr` gets those transitively. If L-mem-1 moves `Arena`/`Rc`/`Arc` to tier 2 and L-mem-2 moves `Atomic` down, the dependency is clean; otherwise `AllocErr` belongs in `std/error` or the prelude (user decision, `OPEN-QUESTIONS.md` B).
- **L-mem-11** `Rc`/`Arc` and `Deref`. **Resolved (Q155):** Q155 leaves `Deref` for `Rc`/`Arc` to the library ("a library choice") and forbids `self` methods on a `Deref` type (E321); the library chooses no `Deref`, so `get`, `clone`, `strong_count`, `ptr_eq` and `try_unwrap` stay methods and access to the shared value is the explicit `r.get()`, which keeps reference-counted access visible, as `unbox` does for an owner (rule stated once, in §Rc and Arc). `spec/memory.md` §2 still says that `&r` and `r.field` are sugar for `r.get()`; that sentence predates Q155 and is superseded here (reported in `OPEN-QUESTIONS.md`, A20).
- **L-mem-9** No `Weak(T)`: cycles leak. Recommend a later `Weak` addition rather than documenting cycles as a user error; `gc(T)` is the cycle-safe alternative.
