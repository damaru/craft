# std/arena: the `Arena` bump allocator

Date: 2026-12-05
Status: Specified-anchor (`memory.md` §1); observers and fallible forms are (new). Split from `std/mem` (Q170).
Tier: 2 (allocates)
Anchor: `spec/memory.md` §1 (arenas); `spec/language.md` §11.3, §9.8, §11.4, §7.2 (interior mutability, Q162); `spec/borrow-checker.md` §10.4, §10.10
Depends on: none beyond the prelude (the allocator)
Replaces: `<stdlib.h>` pool and bump allocators, `alloca`-style scratch buffers, ad-hoc "free everything at once" regions

## Purpose and scope

`Arena` is a bump allocator whose allocations are freed together (`spec/memory.md` §1, `language.md` §11.3). Borrows of its allocations are tied to the arena by the borrow checker, so a use after `reset` or drop is a compile-time error (E001, E011).

It deliberately does not contain `Rc`/`Arc` (`std/rc`), the slice helpers `copy`, `fill`, `zero` or `AllocErr` (`std/mem`), nor the prelude allocation builtins (`box`, `gc.new`, ...). A freestanding arena over a caller-supplied buffer is a later item (`OPEN-QUESTIONS.md` C22): v1's `Arena` is a heap arena.

## Import

```
use arena = include(std/arena.sc);
```

After the import the qualifier `arena` gives `arena.Arena`. `include(std/arena.sc);` brings `Arena` in unqualified.

## Types

`Arena` is a library type built with `unsafe` (`spec/memory.md` §1).

```
pub struct Arena { /* private: chunk list, bump pointer, used, capacity */ }
```

| Property | `Arena` |
|---|---|
| Owner, needs a drop | yes, `Drop` |
| `Copy` | no |
| `Zeroable` | no (a `Drop` type, `language.md` §9.8) |
| `Send` | yes (new, via `unsafe satisfy Send(Arena)`: the arena owns its chunks and, once moved, nothing aliases them across threads; L-arena-3) |
| `Sync` | no (new: `alloc` mutates through `ref`, so `Arena` is on the interior-mutability list, Q162; L-arena-3) |
| GC-carrying | never; rejects GC-carrying elements (E013, §Functions) |
| Variance | n/a |
| C layout | struct of pointers and sizes |

`Arena` cannot be the pointee of a `gc` handle, an arena element or a union field: it needs a drop (E013, E320, `generics.md` §3).

## Requirements

The module declares no requirement. It provides `Drop(Arena)`, written in this unit (`spec/rules.md` H.3). Its `drop` body uses `unsafe`; it frees all chunks as described below and is never called by name. It also declares `unsafe satisfy Send(Arena)` (see Safety) and never `Sync`.

## Functions and methods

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
- `alloc_slice(T, n)`: allocates `n` elements, every byte zero, as `slice_mut(a, T)` (Q162, L-arena-1). `n == 0` returns an empty slice and consumes no arena space (new). Cost O(n) for the zeroing, since a reused arena (after `reset`) is not pre-zeroed (new). Requires `Zeroable(T)` (`language.md` §6.1).
- `reset()`: reclaims every allocation in O(1) without running element drops. It takes `^Arena`, so the borrow checker rejects it while any arena borrow is live (E001, `borrow-checker.md` §10.4, §10.10). Chunks may be retained for reuse or released; which is unspecified (new).
- **Element restrictions, checked at the call.** `alloc` and `alloc_slice` reject:
  - a `T` that needs a drop (`own(T)` or a `Drop` type at any depth) with **E320**. This is the §9.8 *needs a drop* predicate (Q75); no `NoDrop` requirement exists. Note that `Zeroable(T)` does not exclude it: `Option(own(U))` is `Zeroable` and needs a drop. In a generic body an abstract `T` counts as needing a drop, so a generic caller needs `where Copy(T)` for `alloc` and `where Copy(T), Zeroable(T)` for `alloc_slice`;
  - a `T` that contains `gc(U)` (including `Dyn`) with **E013**: the arena buffer is not traced by the collector (`language.md` §11.4).
- **Alignment (new).** Each allocation is aligned for `T`; the bump pointer is rounded up using `alignof(T)` and the allocation size is `sizeof(T)` (language forms, `language.md` §7.1, Q146; in the generic body of `alloc` they are run-time uses, lowered per instantiation to C `sizeof` and to the libsafec macro `SC_ALIGNOF(T)`, which is the C99 idiom `offsetof(struct { char c; T t; }, t)` since C99 has no `alignof`). A `T` whose alignment exceeds the chunk alignment (the largest standard alignment, `memory.md` §3) is rejected at compile time (L-arena-4).
- **Drop of `Arena`.** Dropping an `Arena` at scope exit frees all chunks; it requires that no arena borrow is live. A borrow used after the arena is destroyed is E011 (`language.md` §11.3); where the arena is dropped or moved while a borrow still has a later use, the checker may equivalently report E017 (L-arena-2).
- An object cannot be freed on its own inside an arena (`language.md` §11.3): `free(p)` on a `mut(a, T)` is an error (E012).
- `Arena` is on the closed interior-mutability list (`language.md` §7.2, Q162): the arena cursor is written through `self: ref`, so an `Arena` place is never a C `const`-defined object, and `used()`/`capacity()` may not appear in `requires`/`ensures` (E513, L-arena-5).

(new) Observers and fallible forms, following the `try_box*` convention of `language.md` §11.2:

```
pub fn Arena.try_alloc(T: type, a: lifetime, self: ref(a, Arena), val: T) -> Result(mut(a, T), T);
pub fn Arena.try_alloc_slice(T: type, a: lifetime, self: ref(a, Arena), n: usize) -> Option(slice_mut(a, T))
    where Zeroable(T);
pub fn Arena.used(self: &Arena) -> usize;       // bytes handed out since new/reset, including padding
pub fn Arena.capacity(self: &Arena) -> usize;   // total bytes of all chunks
```

`try_alloc` returns the value back in `Err` on failure, so no owner is lost (the library convention of Q170: operations that have a value to give back return `Result(_, T)`); `try_alloc_slice` is a type-form operation with no value, so it returns `Option`. The element restrictions above (E320, E013) apply unchanged. `used` and `capacity` are O(1).

## Errors

- The module defines no error type. Failures are traps (`language.md` §14.4): allocation failure of `Arena.new` and of `alloc` chunks. The `try_*` forms return the value or `None` instead of aborting.
- Diagnostics raised by misuse: **E320** (arena element needs a drop), **E013** (GC-carrying arena element; `Arena` inside `gc(T)`), **E001** (`reset` or `drop` of an arena with a live borrow), **E011** (arena borrow used after the arena is destroyed), **E012** (`free` on an arena allocation), **E505** (a missing `Copy`/`Zeroable` satisfaction, `Zeroable` for `alloc_slice`).

## Safety

- `unsafe` surface: chunk management, pointer-to-borrow conversions in `alloc`, the `drop` body. None is visible in the signatures.
- Invariants the safe API relies on: every arena allocation is aligned, disjoint from every other, and lives until `reset`/drop; no allocation in an arena needs a drop or holds `gc` (so skipping element drops on `reset` is sound and the collector never misses a root).
- `unsafe satisfy Send(Arena)`: justified because the arena owns all of its chunks, holds only non-`gc`, non-`Drop` data, and once moved to another task nothing aliases the chunks across threads. `Sync` is never satisfied: `alloc` mutates through `ref` (interior-mutability list, Q162).

## C lowering and platform

- `Arena` lowers to a struct holding a pointer to a chunk list, a bump pointer, and the used/capacity counters; chunks come from C99 `calloc`/`free` (`language.md` §11.2). The arena runtime is C99 code in `libsafec`; only programs that name it link it (`language.md` §11.3).
- Freestanding targets (no heap): `Arena` needs an allocator and is unavailable (L-arena-6, `OPEN-QUESTIONS.md` C22).

## Examples

```
use arena = include(std/arena.sc);

struct Node { val: i32, next: ptr(Node) }

fn build() -> i32 {
    var ar = arena.Arena.new(4096);
    var a = ar.alloc(Node { val: 1, next: null });       // mut(a, Node), tied to &ar
    var buf = ar.alloc_slice(u8, 256);                  // zeroed slice_mut
    a.val = a.val + 1;
    buf[0] = 7;
    // ar.reset();   // E001 while a or buf is still used below
    return a.val + (buf[0] as i32);
}                                                         // ar dropped: chunks freed
```

## Open questions

- **L-arena-1** (was L-mem-3) **Resolved (Q162):** the `alloc_slice` result is `slice_mut(a, T)`; `memory.md` §1 is updated.
- **L-arena-2** (was L-mem-4) **Resolved (Q162):** a borrow into a destroyed `Arena` is E011; E017 is the "stored a borrow it may not keep" family.
- **L-arena-3** (was L-mem-5) **Resolved (group C):** `Arena` is `Send` (via `unsafe satisfy Send(Arena)`: moving an arena to another task is sound since `Arena` only holds non-`gc`, non-`Drop` data), never `Sync`, because `alloc` mutates through `ref`.
- **L-arena-4** (was L-mem-6) **Resolved (group C):** reject over-aligned `T` until a target needs it. Over-aligned `T` (alignment above the largest standard alignment, `memory.md` §3) in an arena: reject (as written), or pull aligned chunks through the platform layer. Recommend reject until a target needs it.
- **L-arena-5** (was L-mem-7) **Resolved (Q162):** `Arena` (and `Rc`, `Arc`) are on the closed interior-mutability list of `language.md` §7.2; an `Arena` place is interior-mutable (E513/E503, no C `const` object).
- **L-arena-6** Tier (see `mem.md` L-mem-1). **Resolved (Q170):** `Arena` allocates, so it is Tier 2 in its own module; the slice helpers stay Tier 1 in `std/mem`. A freestanding arena over a caller buffer is C22.
