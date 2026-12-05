# std/rc: `Rc`, `Arc` and their weak handles `Weak`, `ArcWeak`

Date: 2026-12-05
Status: Specified-anchor for `Rc` and `Arc` (`memory.md` §2); the operations beyond `get` and `clone`, and `Weak`/`ArcWeak`, are (new). Split from `std/mem` (Q170); `Weak` added by Q180.
Tier: 2 (allocates)
Anchor: `spec/memory.md` §2 (`Rc`/`Arc`), §2a (container storage rules); `spec/language.md` §9.8, §11.2, §11.4, §7.2 (interior mutability, Q162), Annex A Q127, Q155, Q162, Q170, Q180; `spec/borrow-checker.md` §10.4; `spec/concurrency.md` §3
Depends on: `std/atomic` (`Atomic(usize)`, `Ordering`, inside `Arc`), `std/mem`, `std/error` (the imports named by Q170; see L-rc-4)
Replaces: hand-rolled reference counts (`struct { int refs; ... }`), `shared_ptr`-style counted ownership in C

## Purpose and scope

`std/rc` holds the reference-counted pointers that give shared ownership without a garbage collector (`spec/memory.md` §2):

- `Rc(T)`: single-threaded, plain counters, not `Send`.
- `Arc(T)`: atomic counters (`Atomic(usize)`), `Send` and `Sync` when `T: Send + Sync`.
- `Weak(T)` and `ArcWeak(T)` (Q180): non-owning handles that do not keep `T` alive and can be upgraded to a strong handle while `T` still lives. They break cycles of handles.

It deliberately does not contain the ownership builtins `swap`, `replace`, `take`, `unbox`, `drop`, `free`, `box*` or `gc.*` (prelude, not redeclared), the arena (`std/arena`), the cells (`std/cell`), `Mutex` (`std/sync`) or the atomic cells themselves (`std/atomic`). Garbage-collected memory is the prelude's `gc(T)` (`language.md` §11.4), the cycle-safe alternative to counted handles.

## Import

```
use rc = include(std/rc.sc);
```

After the import the qualifier `rc` gives `rc.Rc`, `rc.Arc`, `rc.Weak`, `rc.ArcWeak`. `include(std/rc.sc);` brings the same names in unqualified.

## Types

All four types are library types built with `unsafe` (`spec/memory.md` §2).

```
pub struct Rc(T: type)      { /* private: ptr(RcBox(T)) */ }
pub struct Arc(T: type)     { /* private: ptr(ArcBox(T)) */ }
pub struct Weak(T: type)    { /* private: ptr(RcBox(T)), null for Weak.empty() */ }
pub struct ArcWeak(T: type) { /* private: ptr(ArcBox(T)), null for ArcWeak.empty() */ }
```

**Two-count layout (Q170).** The heap block of a handle family carries a strong and a weak count from the start; the layout is internal, not ABI:

```
RcBox(T)  { strong: usize,         weak: usize,         value: T }
ArcBox(T) { strong: Atomic(usize), weak: Atomic(usize), value: T }
```

`new` creates the block with `strong == 1` and `weak == 1`: all strong handles together hold **one implicit weak** reference. `T` is dropped when `strong` reaches 0; the block is freed when `weak` reaches 0, which for a block with no `Weak` handles is the same moment (the last strong drop releases the implicit weak). Every `Weak` handle holds one unit of `weak`. The `Arc` counts are `Atomic(usize)`, not `u64` (Q170). Because the block has had two counts since the start, adding `Weak` (Q180) changed no layout.

| Property | `Rc(T)` | `Arc(T)` | `Weak(T)` | `ArcWeak(T)` |
|---|---|---|---|---|
| Owner, needs a drop | yes, `Drop` | yes, `Drop` | yes, `Drop` | yes, `Drop` |
| `Copy` | no: no hidden count increments (design rule 2); use `clone` | no | no | no |
| `Zeroable` | no (a `Drop` type, `language.md` §9.8) | no | no | no |
| `Send` | no | when `T: Send` and `T: Sync` | no | exactly when `Arc(T)` is |
| `Sync` | no | when `T: Send` and `T: Sync` | no | exactly when `Arc(T)` is |
| GC-carrying | when `T` is GC-carrying; the box then lives in traced storage (`language.md` §11.4) | as `Rc(T)` | as `Rc(T)` | as `Rc(T)` |
| Variance in `T` | invariant (new, conservative: a `ptr` inside, `spec/generics.md` §2) | invariant | invariant | invariant |
| C layout | struct holding one pointer | as `Rc(T)` | as `Rc(T)` | as `Rc(T)` |

- Dropping the last strong handle drops `T` (its own `drop`, then its fields in reverse order, `language.md` §9.8) and releases the implicit weak; the block is freed when the weak count then reaches 0.
- All four cannot be the pointee of a `gc` handle, an arena element or a union field: each needs a drop (E013, E320, `generics.md` §3).
- `void` as `T` is E319.

## Requirements

The module declares no requirement. It provides these satisfactions, all written in the unit that declares the type (`spec/rules.md` H.3):

- `Drop(Rc(T))`, `Drop(Arc(T))`, `Drop(Weak(T))`, `Drop(ArcWeak(T))`. Their `drop` bodies use `unsafe`; they run as described above and are never called by name.
- `unsafe satisfy(T: type) Send(Arc(T)) where Send(T), Sync(T) { }` and `unsafe satisfy(T: type) Sync(Arc(T)) where Send(T), Sync(T) { }` (`spec/concurrency.md` §3 "Who may satisfy them"; the anchor states `Arc(T)` is `Send` and `Sync` when `T: Send + Sync`).
- `unsafe satisfy(T: type) Send(ArcWeak(T)) where Send(T), Sync(T) { }` and the same for `Sync` (Q180: `ArcWeak(T)` is `Send`/`Sync` exactly when `Arc(T)` is).
- There is no `Send`/`Sync` satisfaction for `Rc(T)` or `Weak(T)`, so both are neither (`concurrency.md` §3 table lists `Rc(T)`: not `Send`, not `Sync`).

## Functions and methods

### Access (`memory.md` §2)

```
pub fn Rc(T: type).get(a: lifetime, self: ref(a, Rc(T))) -> ref(a, T);
pub fn Arc(T: type).get(a: lifetime, self: ref(a, Arc(T))) -> ref(a, T);
```

- All four types are on the closed interior-mutability list (`language.md` §7.2, Q162, Q180): the counts are written through `self: ref` (`clone`, `upgrade`, `downgrade`), so their places are never C `const`-defined objects, `strong_count()` and `upgrade` are impure and may not appear in `requires`/`ensures` (E513), and the counts live in the heap box (no constant constructors).
- `get` is the only access to the shared value (`memory.md` §2). **`Rc` and `Arc` do not satisfy `Deref` (the rule, in this one place).** A type that satisfies `Deref` may not declare `self` methods (E321, Q155), and `Rc`/`Arc` declare `get`, `clone`, `strong_count`, `ptr_eq`, `downgrade` and `try_unwrap` as `self` methods, so they stay methods and the handle has no `Deref`. The reason is visibility: counted access stays explicit, like `unbox` for an owner. Writing `r.get()` marks every read through a reference-counted handle, and the lifetime of the resulting `ref(a, T)` is the borrow of the handle `r`. Consequently the forms `*r`, `&r` as a borrow of `T`, `r.field`, `r[i]` and a method call that falls through to `T` are errors for a handle `r`; write `r.get().field`, `r.get()[i]`. Everything else in the library follows this: no other file derefs an `Rc` or `Arc` implicitly. The handle cannot be dropped, moved or reassigned while a borrow from `get` is live (`borrow-checker.md` §10.4). There is no `mut(_, T)` access; shared mutation goes through `Mutex(T)` (`std/sync`), or a cell (`std/cell`) inside the `Rc`, as in `Rc(RefCell(T))` (`r.get().borrow_mut()`). `Weak` and `ArcWeak` give no access to `T` at all: the only way in is `upgrade`. O(1), no allocation, no trap.
- Explicit cloning: `r.clone()` is the only way to take a new strong reference. The anchor names `clone` without a signature (see (new) below).
- GC-carrying payload: the box of an `Rc(T)`/`Arc(T)` of a GC-carrying `T` is allocated from the GC binding's traced storage and released through it (`language.md` §11.4, `memory.md` §2).

### Strong handles (new)

The anchor fixes none of these:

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

- `new(v)`: allocates one box holding the two counts (strong 1, weak 1) and `v` with `box` semantics (`language.md` §11.2); allocation failure traps. `try_new` returns `Err(v)` instead (the value-handed-back convention of `try_box`, `language.md` §11.2). Allocates; O(1).
- `clone`: increments the strong count and returns a second handle to the same box. `Rc` uses a plain counter, `Arc` an atomic one (`Atomic(usize)`; increment `Relaxed`, decrement `Release` with an acquire fence before dropping `T`). A count overflow traps (new). O(1), no allocation. `clone` is an inherent method; there is no prelude `Clone` requirement (L-rc-1).
- `strong_count`: the current strong count (the implicit weak is not counted). For `Arc` the value may be stale under concurrency; it is for diagnostics, not synchronisation. `ptr_eq`: address identity of the two boxes.
- `try_unwrap(self)`: when the strong count is 1, moves `T` out and releases the strong handle (the `unbox` rule, `generics.md` §6) returning `Ok(v)`; otherwise returns `Err(self)` unchanged. It consumes the handle and does not drop `T`. After a successful unwrap the strong count is 0, so any `Weak` still pointing at the block upgrades to `None`, and the block is freed when the weak count reaches 0. For `Arc` the 1 to 0 transition is one `cas(1, 0, AcqRel, Relaxed)`, so it cannot race an `ArcWeak.upgrade`. There is no `get_mut` or `make_mut`: the anchor gives no exclusive access.

### Weak handles (Q180)

```
pub fn Rc(T: type).downgrade(self: &Rc(T)) -> Weak(T);
pub fn Weak(T: type).upgrade(self: &Weak(T)) -> Option(Rc(T));
pub fn Weak(T: type).strong_count(self: &Weak(T)) -> usize;
pub fn Weak(T: type).clone(self: &Weak(T)) -> Weak(T);
pub fn Weak(T: type).empty() -> Weak(T);

pub fn Arc(T: type).downgrade(self: &Arc(T)) -> ArcWeak(T);
pub fn ArcWeak(T: type).upgrade(self: &ArcWeak(T)) -> Option(Arc(T));
pub fn ArcWeak(T: type).strong_count(self: &ArcWeak(T)) -> usize;
pub fn ArcWeak(T: type).clone(self: &ArcWeak(T)) -> ArcWeak(T);
pub fn ArcWeak(T: type).empty() -> ArcWeak(T);
```

All are associated functions mirroring `Rc`; the `Arc` forms mirror `Rc` with atomic counts.

- `downgrade`: increments the weak count (a trap on overflow) and returns a weak handle to the same box. O(1), no allocation. It does not change the strong count.
- `upgrade`: returns `Some(strong handle)` and increments the strong count when the strong count is non-zero, `None` once it is 0. After `T` is dropped (or moved out by `try_unwrap`) `upgrade` always returns `None`. For `Weak` this is a load, a test and an increment. **`ArcWeak.upgrade` increments the strong count only if it is non-zero, with a CAS loop**: load the count `n` (`Relaxed`); if `n == 0` return `None`; `cas(n, n + 1, Acquire, Relaxed)`; on `Ok` return the new strong handle, on `Err(current)` retry with `n = current` (`cas` semantics of Q162, `atomic.md` §6). The `Acquire` on success matches the `Release` of the last strong drop, so a successful upgrade sees every write the dropped handles made. It is never a `fetch_add`: that could raise a count already at 0 and resurrect a dropped `T`. A count overflow traps.
- `strong_count` of a weak handle: the current strong count of the box, 0 once `T` is dropped (stale under concurrency for `ArcWeak`).
- `clone`: increments the weak count and returns a second weak handle to the same box.
- `empty()`: a weak handle that refers to no block. It allocates nothing (the pointer is a sentinel null); `upgrade` returns `None`, `strong_count` is 0, `clone` returns another empty handle, and dropping it does nothing. It is the initial value of a `Weak` field that is filled later.
- **Dropping.** A strong handle: decrement strong; at 0 drop `T` in place, then release the implicit weak. A weak handle: decrement weak. Whichever decrement takes the weak count to 0 frees the block. For `Arc` the weak decrement is `Release` with an `Acquire` fence before the free.
- A cycle made only of strong handles is never freed (L-rc-2); put the back-edge in a `Weak`. `gc(T)` is the other cycle-safe choice.
- `Weak` and `ArcWeak` are not `Copy`; both satisfy `Drop`. They hold the block but not `T`, so a live `Weak` never keeps `T`'s resources alive, only the block's memory.

## Errors

- The module defines no error type. Failures are traps (`language.md` §14.4): allocation failure of `new`, count overflow. The `try_*` forms return the value back in `Err` instead of aborting.
- Diagnostics raised by misuse: **E013** (a handle inside `gc(T)`), **E320** (a handle as an arena element), **E001** (a borrow of a handle outliving or conflicting with it), **E304** (an `Rc(T)`, a `Weak(T)`, or an `Arc(T)`/`ArcWeak(T)` with non-`Send`/`Sync` `T` moved into a task), **E319** (`void` payload), **E513** (`strong_count` or `upgrade` in a contract), **E321** (a `self` method declared on a `Deref` type; the reason the handles have no `Deref`).

## Safety

- `unsafe` surface: box management, the counter updates and the CAS loop, pointer-to-borrow conversions in `get`, the in-place drop of `T`, the `drop` bodies, and the `unsafe satisfy Send/Sync` for `Arc(T)` and `ArcWeak(T)`. None is visible in the signatures.
- Invariants the safe API relies on: a block lives while its weak count is positive; the strong count is positive only while `T` is alive and is never raised from 0 (the `ArcWeak.upgrade` CAS loop); `T` is dropped exactly once, by the holder of the last strong handle, before the implicit weak is released; counts never wrap (the operation traps first); `get` returns only shared borrows and only through a strong handle.
- The `Arc` claim: `T: Send + Sync` suffices because `Arc` hands out only `ref(_, T)` and moves `T` out only in `try_unwrap`, which is sequenced by the strong count going from 1 to 0 with one `cas`. `ArcWeak` carries no `T` access, so it has the same bound as `Arc`.
- Cells inside an `Rc` keep the single-thread restriction: `Rc(Cell(T))` is not `Send` because `Rc` is not.

## C lowering and platform

- Each handle lowers to a struct holding one pointer to the box. The box is a C struct of the two counts and the value; allocation uses `calloc`/`free` (`language.md` §11.2), or the GC binding's traced uncollected allocation and release for a GC-carrying `T` (`GC_MALLOC_UNCOLLECTABLE`, `GC_FREE`, `language.md` §11.4). The slot of a dropped `T` in a GC-carrying box is zeroed so a surviving `Weak` keeps nothing alive (new).
- `Arc` counts use the `std/atomic` lowering (`sc_atomicN_*` of the thread binding, `atomic.md` §9); on a target without native atomics the binding implements them with a lock, so `Arc` is always available where an allocator is, and under `single` they are plain loads and stores (Q170).
- Freestanding targets (no heap): `Rc`, `Arc`, `Weak` and `ArcWeak` need an allocator and are unavailable.
- `memory.md` §2a (container storage) is not implemented here: `Vec`/`Map` follow it in their own modules.

## Examples

```
use rc = include(std/rc.sc);

fn share() {
    const r: rc.Rc(i32) = rc.Rc(i32).new(5);
    const r2 = r.clone();                  // explicit; strong count is 2
    const v = r.get();                     // ref(a, i32) tied to r
    // drop(r);                            // E001 while v is live
}                                          // r2 then r dropped; last drop frees the box
```

```
struct Node { name: i32, parent: rc.Weak(Node) }      // the back-edge is weak: no cycle of strong handles

fn link() -> bool {
    const root = rc.Rc(Node).new(Node { name: 1, parent: rc.Weak(Node).empty() });
    const kid  = rc.Rc(Node).new(Node { name: 2, parent: root.downgrade() });
    match kid.get().parent.upgrade() {
        Some(p) => { return p.get().name == 1; }       // p is a strong Rc(Node) while it lives
        None => { return false; }                      // root already dropped
    }
}
```

## Open questions

- **L-rc-1** (was L-mem-8) No prelude `Clone` requirement exists, so `clone` is an inherent method of `Rc`/`Arc` (and of `Weak`/`ArcWeak`). **Resolved (Q180):** `clone` stays inherent in v1 (a future requirement is C27); the escape hatch for containers is `Vec.clone_by` (and `Map.clone_by`), `vec.md` and `map.md`.
- **L-rc-2** (was L-mem-9) No `Weak(T)`: cycles leak. **Resolved (Q180):** `Weak` and `ArcWeak` are in v1, on the two-count layout of Q170 (§Types, §Weak handles); a cycle made only of strong handles still leaks, and `gc(T)` is the cycle-safe alternative.
- **L-rc-3** (was L-mem-11) `Rc`/`Arc` and `Deref`. **Resolved (Q155):** Q155 leaves `Deref` for `Rc`/`Arc` to the library ("a library choice") and forbids `self` methods on a `Deref` type (E321); the library chooses no `Deref`, so `get`, `clone`, `strong_count`, `ptr_eq`, `downgrade` and `try_unwrap` stay methods and access to the shared value is the explicit `r.get()`, which keeps reference-counted access visible, as `unbox` does for an owner (rule stated once, in §Access). `spec/memory.md` §2 still says that `&r` and `r.field` are sugar for `r.get()`; that sentence predates Q155 and is superseded here (reported in `OPEN-QUESTIONS.md`, A20).
- **L-rc-4** **Resolved (group C):** drop `std/mem` and `std/error` from `Depends on` if nothing needs them. Imports. Q170 lists `std/mem` and `std/error` among this module's imports, but no operation here uses `AllocErr` (the fallible forms return the value back) and no `Error` satisfaction is written. Recommend dropping both from `Depends on` if nothing needs them when the module is implemented.
