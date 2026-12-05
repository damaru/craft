# std/mem: slice memory helpers and `AllocErr`

Date: 2026-12-05
Status: Candidate (the slice helpers and `AllocErr` are (new); `spec/stdlib.md` §2 lists the helpers as key contents). The arena and the reference-counted pointers that this module used to hold moved to `std/arena` and `std/rc` (Q170).
Tier: 1 (no allocator)
Anchor: none (context: `spec/language.md` §11.2 `try_box*` and allocation failure, §14.4 traps, §9.9 `requires`; `spec/stdlib.md` §2)
Depends on: `std/error` (`Error(AllocErr)`)
Replaces: `<string.h>` (`memcpy`, `memmove`, `memset`); the `NULL` return of `malloc` as an out-of-memory report

## Purpose and scope

`std/mem` holds the safe bulk-memory operations on slices that replace `memcpy`/`memmove`/`memset`, and `AllocErr`, the one error value of a fallible allocation.

- (new) `copy`, `copy_within`, `fill`, `zero`: slice helpers (`spec/stdlib.md` §2 lists them as key contents).
- (new) `AllocErr`: the error of the `try_*` operations of `std/vec`, `std/str` and `std/map` that have no value to hand back (`Vec.try_reserve`, `Map.try_with_capacity`, `String.try_push_str`, `String.try_from_str`).

It deliberately does not contain `Arena` (`std/arena`), `Rc`/`Arc`/`Weak`/`ArcWeak` (`std/rc`), the cells (`std/cell`), `Vec(T)` or `Map(K, V)` (`std/vec`, `std/map`), or `Mutex`/`Atomic` (`std/sync`, `std/atomic`). It does not contain the ownership builtins `swap`, `replace`, `take`, `unbox`, `drop`, `free`, the allocation builtins `box`, `box_zeroed`, `try_box`, `try_box_zeroed` (Q165) or the `gc.new`, `gc.zeroed`, `gc.try_new`, `gc.from_box` functions (Q166): they are prelude names (`spec/language.md` §13.1, `spec/modules-and-tooling.md` §2) and are not redeclared. Garbage-collected memory is the prelude's `gc(T)` (`spec/language.md` §11.4).

## Import

```
use mem = include(std/mem.sc);
```

After the import the qualifier `mem` gives `mem.AllocErr`, `mem.copy`, `mem.copy_within`, `mem.fill`, `mem.zero`. `include(std/mem.sc);` brings the same names in unqualified.

## Types

```
pub struct AllocErr { pub size: usize }          // (new) failed allocation of `size` bytes
```

`AllocErr` is a plain struct carrying `size`, the byte count of the request that failed (`SIZE_MAX` when the size computation overflowed): `Copy`, `Zeroable`, `Send`, `Sync`, not an owner, not GC-carrying, no drop, C layout `struct { size_t size; }`. It is a library type, not a prelude one, because no builtin returns it (Q170): the prelude `try_box` and `gc.try_new` return the value back in `Err` and `try_box_zeroed` returns `None` (`language.md` §11.2).

**Convention for fallible allocation (Q170).** Operations that have a value to give back return `Result(_, T)` with that value (`Vec.try_push`, `Map.try_insert`, `Arena.try_alloc`, `Rc.try_new`, `Arc.try_new`, `try_box`, `gc.try_new`); type-form operations with no value return `Option` (`Arena.try_alloc_slice`, `try_box_zeroed`); operations with neither use `AllocErr` (`Vec.try_reserve`, `Map.try_with_capacity`, `String.try_push_str`, `String.try_from_str`).

## Requirements

The module declares no requirement. It provides one satisfaction, written in the unit that declares the type (`spec/rules.md` H.3, place 2):

- `Error(AllocErr)`: `message` returns `"out of memory"`, a `str(static)`. This module imports only `std/error` (Tier 1, `error.md`).

## Functions and methods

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

- `AllocErr` (§Types) is the module's one error type; `mem` itself returns no `Result`. Failures are traps (`language.md` §14.4): a failed `requires` of the slice helpers.
- Diagnostics raised by misuse: **E505** (a missing `Copy`/`Zeroable` satisfaction for the slice helpers).

## Safety

- The slice helpers are safe; internally they lower to `memcpy`/`memmove`/`memset`, with the invariant that `T: Copy` has no drop and `Zeroable` has a valid all-zero value.

## C lowering and platform

- `copy` lowers to `memcpy`, `copy_within` to `memmove`, `zero` to `memset(p, 0, n * sizeof(T))`, `fill` to a loop (or `memset` for one-byte `T`). `zero` is valid for every `Zeroable` `T` by the definition of `Zeroable` (all-zero bit pattern is a valid value, §6.1), the same property `calloc` lowering relies on.
- `AllocErr` lowers to `struct { size_t size; }`.
- Freestanding targets (no heap): the whole module is available (L-mem-1): the slice helpers have no dependency and `AllocErr` is plain data.
- `memory.md` §2a (container storage) is not implemented here: `Vec`/`Map` follow it in their own modules.

## Examples

```
use mem = include(std/mem.sc);

fn zero_tail(buf: ^[]u8) {
    mem.zero(u8, ^buf[8..]);               // exclusive range slice of the tail
    mem.copy_within(u8, buf, 0, 4, 4);     // overlapping move inside one slice
}
```

## Open questions

- **L-mem-1** Tier: the catalogue puts `std/mem` in Tier 1 ("no dynamic allocator required", `stdlib.md` §1), but `Arena`, `Rc`, `Arc` allocate. **Resolved (Q170):** the three types left (`std/arena`, `std/rc`, Tier 2); `std/mem` is Tier 1 and keeps only the slice helpers and `AllocErr`.
- **L-mem-2** `Arc` uses an atomic count, which belonged to the Tier 3 `std/sync`. **Resolved (Q170):** `Atomic` moved to the Tier 1 `std/atomic` and `Arc` to `std/rc`; `std/mem` has no atomic dependency.
- **L-mem-3 to L-mem-7, L-mem-11** Moved with the types: the `Arena` items to `arena.md` (L-arena-1 to L-arena-5), the `Rc`/`Arc` `Deref` item to `rc.md` (L-rc-3).
- **L-mem-8, L-mem-9** Moved to `rc.md` (L-rc-1, L-rc-2), both resolved (Q180).
- **L-mem-10** Home of `AllocErr` (was L-vec-7, L-str-8). **Resolved (Q170):** a library type in `std/mem`, not in the prelude (no builtin returns it), a `Copy` struct carrying `size: usize`; `std/mem` stays Tier 1 and imports only `std/error`, so a Tier 2 module importing `AllocErr` gets no Tier 3 dependency.
