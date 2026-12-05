# std/vec: growable array `Vec(T)`

- **Date:** 2026-12-05
- **Status:** Specified-anchor. Anchors govern; additions are marked **(new)**.
- **Tier:** 2 (allocated; with a GC binding, `Vec` of a GC-carrying `T` uses traced storage).
- **Anchor:** `spec/modules-and-tooling.md` §2 (`std/vec` row); `spec/memory.md` §2a (storage, drops, growth); `spec/language.md` §4.5, §7.1 (indexing), §8.5 (iterator `for`), §9.8 (`Drop`, `Copy`), §11.2, §11.4, §11.6, §14.4; `spec/borrow-checker.md` §10.4.
- **Depends on:** `std/mem` (`AllocErr`, resolved L-vec-7), `std/fmt` (`FmtSink`, `FmtErr`: the `FmtSink(Vec(u8))` satisfaction of §4). Otherwise prelude only. `std/str` builds `String` on `Vec(u8)`; `std/map` builds `Map` on `Vec`.
- **Replaces:** hand-written `malloc`/`realloc`/length/capacity triples of C.

## 1. Purpose and scope

`Vec(T)` is the one growable, contiguous, owning array of SafeC. It gives bounds-checked indexing through the `Index*` requirements of `language.md` §7.1, iteration through the `IntoIter`/`Iterator` protocol of §8.5, borrowed views as slices, and deterministic element drops (`memory.md` §2a).

It deliberately does not provide: element-wise higher-order operations (`map`, `retain`, `sort_by`, ...), which wait on a closure-passing convention and on `std/slice` (open question L-vec-5); searching and sorting (`std/slice` works on `as_slice()`); a `Clone` operation for non-`Copy` elements (the language has no `Clone` requirement, L-vec-6); a small-vector or fixed-capacity variant; a separate GC-backed vector (`memory.md` §2a: one type, storage chosen per instantiation).

## 2. Import

```
use vec = include("std/vec.sc");     // vec.Vec(T), vec.VecIter, ...
include("std/vec.sc");                // Vec, VecIter, ... unqualified
```

After import: `Vec`, `VecIntoIter`, `VecIter`, `VecIterMut` and the satisfactions of §4. `AllocErr` is declared in `std/mem` and is **not** re-exported: a program that names it imports `std/mem`. No prelude name is redeclared.

## 3. Types

```
pub struct Vec(T: type) { ptr: ptr(T), len: usize, cap: usize }          // fields private
pub struct VecIntoIter(T: type) { /* private */ }                         // (new) owns the remaining elements and the buffer
pub struct VecIter(a: lifetime, T: type) { /* private */ }                // (new) yields ref(a, T)
pub struct VecIterMut(a: lifetime, T: type) { /* private */ }             // (new) yields mut(a, T)
```

| Property | `Vec(T)` | Source |
|---|---|---|
| Owner | always: it owns a buffer that must be released exactly once | `memory.md` §2a, §9.8 |
| `Copy`, `Zeroable` | never (it satisfies `Drop`, `language.md` §9.8) | `language.md` §9.8, §6.1 |
| `Drop` | satisfied for every `T`; dropping drops the live elements in reverse index order, then frees the buffer. Element drops run only when `T` needs a drop. See L-vec-2 for the anchor's wording | `memory.md` §2a |
| `Send` / `Sync` | `unsafe satisfy(T: type) Send(Vec(T)) where Send(T)` and likewise `Sync` where `Sync(T)`; without these lines the `ptr(T)` field would make `Vec` neither | `concurrency.md` §3 |
| GC-carrying | exactly when `T` is | `language.md` §11.4 |
| Variance | invariant in `T` (stored under `ptr(T)`, and mutable access through `^v`) | `borrow-checker.md` §10.6 |
| C layout | `struct { T *ptr; size_t len; size_t cap; }`, one per instantiation, mangled per `language.md` §6.8 | §9 |

`AllocErr` (allocation failure of a `try_*` operation) is the plain struct of `std/mem` (`mem.AllocErr`, `mem.md` §Types): `Copy`, `Send`, `Sync`, satisfies `Error`. Consistency pass: it was declared here in the first draft; its single home is now `std/mem`, and `std/vec`, `std/str` and `std/map` import it (L-vec-7, L-str-8).

`VecIntoIter(T)` is an owner (it owns the not-yet-yielded elements) and satisfies `Drop`: dropping it drops the remaining elements in reverse order and frees the buffer. `VecIter(a, T)` and `VecIterMut(a, T)` hold the borrow of the vector for `a` (§8.5: the iterator holds the borrow for the whole loop). `VecIter` is `Copy` (it is a shared view); `VecIterMut` is not.

## 4. Requirements and satisfactions

`std/vec` declares no requirement. It writes these satisfactions (all in the unit that declares `Vec`, `rules.md` H.3 place 2, except where L-vec-3 says otherwise). Method names are the requirement operation names of `language.md` §7.1.

```
satisfy(T: type) Index(Vec(T), usize, T) where Copy(T)    { const has = Vec(T).has; const get = Vec(T).get; }
satisfy(T: type) IndexRef(Vec(T), usize, T)               { const has = Vec(T).has; const get_ref = Vec(T).get_ref; }
satisfy(T: type) IndexMut(Vec(T), usize, T)               { const has = Vec(T).has; const get_mut = Vec(T).get_mut; }
satisfy(T: type) IndexSet(Vec(T), usize, T)               { const set = Vec(T).set; }

satisfy(T: type) IntoIter(Vec(T), VecIntoIter(T))                         { const into_iter = Vec(T).into_iter; }
satisfy(a: lifetime, T: type) IntoIter(ref(a, Vec(T)), VecIter(a, T))    { const into_iter = Vec(T).iter; }
satisfy(a: lifetime, T: type) IntoIter(mut(a, Vec(T)), VecIterMut(a, T)) { const into_iter = Vec(T).iter_mut; }
satisfy(T: type) Iterator(VecIntoIter(T), T)                              { const next = VecIntoIter(T).next; }
satisfy(a: lifetime, T: type) Iterator(VecIter(a, T), ref(a, T))         { const next = VecIter(a, T).next; }
satisfy(a: lifetime, T: type) Iterator(VecIterMut(a, T), mut(a, T))      { const next = VecIterMut(a, T).next; }
```

- `Index` needs `Copy(T)` because `get` returns the element by value (`language.md` §7.1: "`Index` only when `V: Copy`"); the other three need nothing.
- The index type is `usize`. `language.md` §7.1 says "a growable array takes an integer index" and §4.3 lets array indices have any integer type; the satisfactions above are for `usize` only (L-vec-1).
- The `ref(a, Vec(T))` and `mut(a, Vec(T))` rows are the ones `modules-and-tooling.md` §2 assigns to `std/vec`; `rules.md` H.3 does not let this unit write them (L-vec-3).
- Resulting statements: `v[i]` reads (copy) or borrows (`&v[i]`, `^v[i]`); `v[i] = e` is `IndexSet.set`; `v[i] += e` uses `IndexMut` (`language.md` §7.1); `v[i].f = e` borrows exclusively with `get_mut`. `for x in v` consumes `v` and yields `T`; `for x in &v` yields `ref(a, T)`; `for x in ^v` yields `mut(a, T)`.
- (new) `satisfy FmtSink(Vec(u8)) { const write_bytes = Vec(u8).fmt_write_bytes; }` with `pub fn Vec(u8).fmt_write_bytes(self: mut(Vec(u8)), b: []u8) -> Result(void, FmtErr)`: appends `b` (`extend_from_slice`), never fails except by the allocation trap (`FmtErr.Full` is never returned), so `fmt.write(^v, &x)` appends text to a byte vector. Legal here by `rules.md` H.3 place 2 (head type `Vec`); `std/fmt` cannot write it (Tier 1) and `std/io` cannot (neither the requirement's nor the type's unit). `std/io`'s `Writer(Vec(u8))` is a separate satisfaction in `std/io`.
- `Vec(T)` satisfies no `PartialEq`/`Eq`/`Hash`: those operations take their operands by value (`generics.md` §4) and would consume the vectors (L-vec-6). Compare `a.as_slice()` with `std/slice`.

## 5. Functions and methods

Unless stated, an operation does not allocate, is O(1), and cannot fail. Growth is geometric, so `push` is amortised O(1); the exact growth factor and the capacity after any operation are implementation-defined (`len <= capacity`, and `capacity` never decreases except through `shrink_to_fit`).

### 5.1 Construction

```
pub fn Vec(T: type).new() -> Vec(T);                                           // anchor: used by map.sc
pub fn Vec(T: type).with_capacity(cap: usize) -> Vec(T);                       // (new)
pub fn Vec(T: type).try_with_capacity(cap: usize) -> Result(Vec(T), AllocErr); // (new)
pub fn Vec(T: type).from_slice(s: []T) -> Vec(T) where Copy(T);                // (new)
pub fn Vec(T: type).clone(self: ref(Vec(T))) -> Vec(T) where Copy(T);          // (new)
```

- `new` returns an empty vector with capacity 0 and performs no allocation.
- `with_capacity` allocates room for `cap` elements; it traps on allocation failure or when `cap * size_of(T)` overflows `usize` (trap kind `capacity overflow`). `try_with_capacity` returns `Err(AllocErr)` instead.
- `from_slice` and `clone` allocate `len` elements and copy bitwise. Both trap on allocation failure.

### 5.2 Size and capacity

```
pub fn Vec(T: type).len(self: ref(Vec(T))) -> usize;
pub fn Vec(T: type).is_empty(self: ref(Vec(T))) -> bool;
pub fn Vec(T: type).capacity(self: ref(Vec(T))) -> usize;
pub fn Vec(T: type).reserve(self: mut(Vec(T)), extra: usize);                  // (new) allocates; traps on failure or overflow
pub fn Vec(T: type).try_reserve(self: mut(Vec(T)), extra: usize) -> Result(void, AllocErr);  // (new)
pub fn Vec(T: type).shrink_to_fit(self: mut(Vec(T)));                          // (new) may reallocate
```

`reserve` ensures `capacity >= len + extra` and is a growth: an element borrow held across it is E015 (`language.md` §11.6). The result of `try_reserve` is a `Result(void, ...)`, so a call is used as `v.try_reserve(n)?;` (`language.md` §4.3c).

### 5.3 Adding and removing elements

```
pub fn Vec(T: type).push(self: mut(Vec(T)), v: T);                              // allocates when len == cap
pub fn Vec(T: type).try_push(self: mut(Vec(T)), v: T) -> Result(void, T);       // (new) Err(v) gives the value back
pub fn Vec(T: type).pop(self: mut(Vec(T))) -> Option(T);                        // (new) None when empty; moves the element out, no drop
pub fn Vec(T: type).insert(self: mut(Vec(T)), idx: usize, v: T)
    requires(idx <= self.len());                                                // (new) O(len - idx); shifts the tail right
pub fn Vec(T: type).remove(self: mut(Vec(T)), idx: usize) -> T
    requires(idx < self.len());                                                 // (new) O(len - idx); order-preserving
pub fn Vec(T: type).swap_remove(self: mut(Vec(T)), idx: usize) -> T
    requires(idx < self.len());                                                 // (new) O(1); moves the last element into the hole
pub fn Vec(T: type).truncate(self: mut(Vec(T)), n: usize);                      // (new) no-op when n >= len; drops removed elements in reverse order
pub fn Vec(T: type).clear(self: mut(Vec(T)));                                   // (new) truncate(0); keeps the buffer
pub fn Vec(T: type).append(self: mut(Vec(T)), other: mut(Vec(T)));             // (new) moves all of other to the end; other becomes empty
pub fn Vec(T: type).extend_from_slice(self: mut(Vec(T)), s: []T) where Copy(T); // (new)
pub fn Vec(T: type).resize(self: mut(Vec(T)), n: usize, fill: T) where Copy(T); // (new) grows with copies of fill, or truncates
```

- `push`, `try_push`, `insert`, `append`, `extend_from_slice`, `resize` may grow the buffer: they need `^v` and are E001 while any borrow of an element or slice of `v` is live, reported as E015 when the borrow conflicts with the growth call (`language.md` §11.6).
- `push` traps on allocation failure (`alloc_*` behaviour, `language.md` §11.2). `try_push` never traps for allocation; it hands the element back so no owner is lost (the convention of `try_alloc_own`).
- `pop`, `remove` and `swap_remove` move the element to the caller; it is not dropped again (`memory.md` §2a). `truncate` and `clear` drop the removed elements, last to first.
- A violated `requires` is checked at run time unless discharged statically and then traps with a message naming the clause (`language.md` §14.4).
- `append` with `other` aliasing `self` is excluded by the borrow checker (two `mut` borrows, E001).

### 5.4 Element access (the `Index*` operations)

```
pub fn Vec(T: type).has(self: ref(Vec(T)), key: usize) -> bool;                // key < len
pub fn Vec(T: type).get(self: ref(Vec(T)), key: usize) -> T
    where Copy(T) requires(self.has(key));
pub fn Vec(T: type).get_ref(a: lifetime, self: ref(a, Vec(T)), key: usize) -> ref(a, T)
    requires(self.has(key));
pub fn Vec(T: type).get_mut(a: lifetime, self: mut(a, Vec(T)), key: usize) -> mut(a, T)
    requires(self.has(key));
pub fn Vec(T: type).set(self: mut(Vec(T)), key: usize, value: T);              // replaces; the old element is dropped
```

`get`, `get_ref` and `get_mut` carry the `requires` of the requirement; failing it is the bounds-check trap `index out of bounds`. `set` has no `requires` (`language.md` §7.1) and bounds-checks like the prelude array satisfaction: `key >= len` traps. `set` never grows the vector; it replaces an existing element (Q43: assignment drops the old value). Appending is `push`.

Checked, non-trapping access (**new**):

```
pub fn Vec(T: type).at(a: lifetime, self: ref(a, Vec(T)), idx: usize) -> Option(ref(a, T));
pub fn Vec(T: type).at_mut(a: lifetime, self: mut(a, Vec(T)), idx: usize) -> Option(mut(a, T));
pub fn Vec(T: type).first(a: lifetime, self: ref(a, Vec(T))) -> Option(ref(a, T));
pub fn Vec(T: type).last(a: lifetime, self: ref(a, Vec(T))) -> Option(ref(a, T));
pub fn Vec(T: type).last_mut(a: lifetime, self: mut(a, Vec(T))) -> Option(mut(a, T));
pub fn Vec(T: type).swap_at(self: mut(Vec(T)), i: usize, j: usize)
    requires(i < self.len() && j < self.len());                                // exchanges two elements; i == j is a no-op
```

These are the "lookup that reports absence without trapping" that `language.md` §7.1 assigns to the library. (`swap_at` avoids the prelude name `swap`.)

### 5.5 Views

```
pub fn Vec(T: type).as_slice(a: lifetime, self: ref(a, Vec(T))) -> slice(a, T);          // (new) shared view of [0, len)
pub fn Vec(T: type).as_mut_slice(a: lifetime, self: mut(a, Vec(T))) -> slice_mut(a, T);  // (new) exclusive view of [0, len)
```

The slice is a shared (resp. exclusive) borrow of the vector for `a`: while it is live, growth, `pop`, `clear` and every other `^v` operation is E001/E015 (`borrow-checker.md` §10.4). Both are O(1) and return a slice whose length is the current `len`. Range indexing `v[lo..hi]`, `^v[lo..hi]`, `v[..]` is used on vectors by the anchored examples (`spec/errors.md` §2.3, `spec/examples/json_rpc.sc`); it means `v.as_slice()[lo..hi]` (L-vec-4). `raw_ptr(v.as_slice())` gives the element pointer (`language.md` §13.1).

### 5.6 Iteration

```
pub fn Vec(T: type).into_iter(self: Vec(T)) -> VecIntoIter(T);                          // consumes
pub fn Vec(T: type).iter(a: lifetime, self: ref(a, Vec(T))) -> VecIter(a, T);
pub fn Vec(T: type).iter_mut(a: lifetime, self: mut(a, Vec(T))) -> VecIterMut(a, T);
pub fn VecIntoIter(T: type).next(self: mut(VecIntoIter(T))) -> Option(T);
pub fn VecIter(a: lifetime, T: type).next(self: mut(VecIter(a, T))) -> Option(ref(a, T));
pub fn VecIterMut(a: lifetime, T: type).next(self: mut(VecIterMut(a, T))) -> Option(mut(a, T));
```

All yield elements in index order, O(1) per step, no allocation. `VecIntoIter` yields `T` by move; elements not yielded when the iterator is dropped (including `break` out of the loop) are dropped with it. The `for` loop of §8.5 holds the vector borrowed, so `v.push(..)` in the body is E001 (E015).

### 5.7 Raw access (**new**)

```
pub unsafe fn Vec(T: type).from_raw_parts(p: ptr(T), len: usize, cap: usize) -> Vec(T);
pub unsafe fn Vec(T: type).set_len(self: mut(Vec(T)), n: usize);
pub fn Vec(T: type).into_raw_parts(self: Vec(T)) -> (ptr(T), usize, usize);
```

For `std/str`, `std/io` and FFI. `from_raw_parts` requires that `p` came from `into_raw_parts` of a `Vec(T)` (same allocator mechanism, `cap` unchanged) or is null with `cap == 0`; `set_len` requires `n <= capacity` and that elements `[0, n)` are initialised. `into_raw_parts` is safe: it only gives up ownership (the buffer leaks unless it is reassembled).

## 6. Errors

- `AllocErr` (`std/mem`): returned by `try_with_capacity` and `try_reserve`.
- Traps (`language.md` §14.4): index out of bounds (`get*`, `set`), a failed `requires` (`insert`, `remove`, `swap_remove`, `swap_at`), allocation failure of the non-`try_` growth operations, `capacity overflow`.
- Diagnostics raised by misuse: E001 (a `^v` operation while a borrow is live), E015 (the same, naming the growth call), E505 (`v[i]` read of a non-`Copy` `T` with no `IndexRef` use, `get` of a non-`Copy` element, `Index` without `Copy(T)`), E002 (use of `v` after `for x in v` consumed it, or after a `push`'s argument moved), E013 (a `Vec(T)` of any `T` inside `gc(...)`, because `Vec` needs a drop), E320 (a `Vec` element or value in an arena allocation).

## 7. Safety

- `unsafe` surface: the buffer is a raw `ptr(T)`; `std/vec` is written with `unsafe` (`memory.md` §2a). The public API is safe except `from_raw_parts` and `set_len` (§5.7).
- Invariants relied on: `len <= cap`; elements `[0, len)` are initialised and exclusively owned; `ptr` is null exactly when `cap == 0`; elements are never duplicated by growth (bitwise move, no drop); no element is dropped twice (`pop`/`remove` move out).
- Growth moves elements bitwise and never drops them (`memory.md` §2a); the borrow checker is what keeps a stale `ref(a, T)` from surviving it (E015).
- `unsafe satisfy Send/Sync` lines of §3 assert thread safety exactly when `T` has it.
- A trap inside `drop` of an element aborts (`language.md` §9.8), so no half-dropped vector is observable.

## 8. C lowering and platform

- `Vec(T)` lowers to `struct { T *ptr; size_t len; size_t cap; }`; the instantiation is emitted per unit (`generics.md` §1, Q71).
- Buffer allocation uses `calloc`, `realloc` and `free` from `<stdlib.h>` (`language.md` §11.2; `realloc` preserves the bytes, which is the bitwise move of §5.3). For a GC-carrying `T` the buffer comes from the GC binding's traced uncollected storage and is released with its matching free (`language.md` §11.4, `memory.md` §2a); the choice is per instantiation.
- A `[0]T` or zero-sized element is stored with its one-byte size (`language.md` §4.3), so no zero-size allocation occurs.
- Indexing lowers to a bounds check against `len` followed by `ptr[i]`; `--f-disable-boundscheck` removes it (`language.md` §4.3).
- Freestanding: usable wherever an allocator is linked (tier 2); the `try_*` operations are the way to report allocation failure there.

## 9. Examples

```
use vec = include("std/vec.sc");

fn sum(xs: []i64) -> i64 {
    var t: i64 = 0;
    for x in xs { t += x; }
    return t;
}

fn demo() -> i64 {
    var v = Vec(i64).new();
    for i in 0..10 { v.push(i as i64); }
    v[3] = 40;                       // IndexSet.set, bounds-checked
    v[4] += 1;                       // IndexMut.get_mut
    const last = v.pop() or 0;       // Option(i64) with fallback
    const total = sum(v.as_slice());
    for x in &v { /* x: ref(_, i64) */ }
    return total + last;
}   // v dropped: elements, then buffer

fn grow_safely(v: mut(Vec(String))) -> usize {
    const first = v.first();          // shared borrow of *v
    // v.push(String.new());          // E015: growth while `first` is live
    return v.len();
}
```

## 10. Open questions

1. **L-vec-1: index type.** `language.md` §7.1 says a growable array takes "an integer index" and §4.3 lets arrays take any integer type; satisfactions here are for `usize` only. Options: (a) `usize` only; other types use `as` (recommended: matches Q69, one signature per operation, no overloading); (b) compiler-provided prelude satisfactions for every integer type like arrays (G.4.0), which a library cannot write without a generic integer requirement.
2. **L-vec-2: when `Vec` satisfies `Drop`.** `memory.md` §2a says `Vec`/`Map` satisfy `Drop` "exactly when their element types need a drop". Read literally, `Vec(u8)` would have no `Drop` and, being a struct of `ptr`, `usize`, `usize`, would be `Copy` under `language.md` §9.8, so two copies would share one buffer. This file reads the sentence as "element drops run exactly when `T` needs a drop" and makes `Vec(T)` an owner with `Drop` for every `T` (also what `examples/map.sc` assumes, and what `String` needs, `memory.md` §4a). Consequence: `Vec(Dyn)` needs a drop, so `DynList` cannot hold a `Vec` (E013, `language.md` §11.4); `std/dyn` uses private collectable storage (L-dyn-3). Recommended: amend `memory.md` §2a to the owner reading.
3. **L-vec-3: iteration satisfactions and the orphan rule.** `modules-and-tooling.md` §2 gives `std/vec` the `IntoIter` satisfactions for `ref(a, Vec(T))` and `mut(a, Vec(T))`. `rules.md` H.3 allows a satisfaction only in the requirement's unit or the unit of the head type of the first argument, and a builtin constructor such as `ref` has no head type (place 1 only), so `std/vec` may not write them (E507). Options: (a) amend H.3 to look through `ref`/`mut` to the head type (recommended); (b) make the two satisfactions prelude entries; (c) iterate borrowed vectors through `v.iter()` only, and drop the `for x in &v` form.
4. **L-vec-4: range indexing on `Vec`.** `language.md` §4.3 defines `a[lo..hi]` for places of array, slice and `str` type, but the anchored examples write `raw[..]` and `resp[..]` on `Vec(u8)`. This file takes it as `as_slice()` plus the range. Options: (a) state in §4.3 that a `Vec(T)` place is range-indexable by the library (recommended); (b) require `v.as_slice()[lo..hi]` and fix the examples.
5. **L-vec-5: higher-order and search operations.** `retain`, `map`, `sort_by`, `dedup_by`, `contains` need either a closure-passing convention for library methods (`ref(a, (A) -> R)` parameters) or `std/slice`. Recommended: keep them in `std/slice` over `[]T`/`^[]T`, reached through `as_slice`/`as_mut_slice`.
6. **L-vec-6: no `Clone`, no equality.** Only `Copy` elements can be duplicated, and `PartialEq.equals(a: T, b: T)` takes operands by value, so no `Vec` equality or `Hash` exists. Options: add a prelude `Clone` requirement and a borrowed equality (`eq_ref`) (recommended with `std/hash`'s borrowed `Hash`), or leave it to `std/slice`.
7. **L-vec-7: home of `AllocErr`.** Resolved in consistency pass: `std/mem` declares `AllocErr` (`mem.md`); `std/vec`, `std/str`, `std/map` import it. Side effect recorded in `OPEN-QUESTIONS.md` (B): `std/vec` now depends on `std/mem`, which depends on `std/sync` (for `Arc`, L-mem-2), so the dependency graph has a tier-1/2 to tier-3 edge until `Atomic` moves down or `Arc` moves to `std/sync`. Alternative homes: `std/error` (cycle with `std/str`, L-error-1) or the prelude.
8. **L-vec-8: `std/vec` and the prelude names.** The method name `swap_at` was chosen over `swap` to avoid reading as the prelude builtin; `Atomic.swap` (`concurrency.md` §5.3) shows methods may reuse the name. Recommended: allow `swap` and rename if the language confirms methods never clash.
