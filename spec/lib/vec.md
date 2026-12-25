# std/vec: growable array `Vec(T)`

- **Tier:** 2 (allocated; with a GC binding selected, `Vec` buffers use the binding's traced uncollectable storage).
- **Depends on:** `std/mem` (`AllocErr`, resolved), `std/rw` (`Writer`, `IoErr`: the `Writer(Vec(u8))` implementation of §4), `std/hash` (`Hash`: the `Hash(Vec(T))` implementation of §4). Otherwise prelude only. `std/str` builds `String` on `Vec(u8)`; `std/map` builds `Map` on `Vec`.
- **Replaces:** hand-written `malloc`/`realloc`/length/capacity triples of C.

## 1. Purpose and scope

`Vec(T)` is the one growable, contiguous, owning array of Craft. It gives bounds-checked indexing through the `Index*` protocols of `language.md` §7.1, iteration through the `IntoIter`/`Iterator` protocol of §8.5, borrowed views as slices, and deterministic element drops (`memory.md` §2a).

It deliberately does not provide: element-wise higher-order operations (`map`, `retain`, `sort_by`,...), which wait on a closure-passing convention and on `std/slice` (outside this specification); searching and sorting (`std/slice` works on `as_slice()`); a `Clone` protocol (the language has none; `clone_by` takes the copying function for non-`Copy` elements); a small-vector or fixed-capacity variant; a separate GC-backed vector (`memory.md` §2a: one type, storage chosen per instantiation).

## 2. Import

```
use vec = include(std/vec.craft);     // vec.Vec(T), vec.VecIter, ...
include(std/vec.craft);                // Vec, VecIter, ... unqualified
```

After import: `Vec`, `VecIntoIter`, `VecIter`, `VecIterMut` and the implementations of §4. `AllocErr` is declared in `std/mem` and is **not** re-exported: a program that names it imports `std/mem`. No prelude name is redeclared.

## 3. Types

```
pub struct Vec(T: type) { ptr: ptr(T), len: usize, cap: usize }          // fields private
pub struct VecIntoIter(T: type) { /* private */ }                         // owns the remaining elements and the buffer
pub struct VecIter(a: lifetime, T: type) { /* private */ }                // yields ref(a, T)
pub struct VecIterMut(a: lifetime, T: type) { /* private */ }             // yields mut(a, T)
```

| Property | `Vec(T)` | Source |
|---|---|---|
| Owner | always: it owns a buffer that must be released exactly once | `memory.md` §2a, §9.8 |
| `Copy`, `Zeroable` | never (it implements `Drop`, `language.md` §9.8) | `language.md` §9.8, §6.1 |
| `Drop` | implemented for every `T`; dropping drops the live elements in reverse index order, then frees the buffer. Element drops run only when `T` needs a drop | `memory.md` §2a |
| `Send` / `Sync` | `unsafe implement(T: type) Send(Vec(T)) where Send(T)` and likewise `Sync` where `Sync(T)`; without these lines the `ptr(T)` field would make `Vec` neither | `concurrency.md` §3 |
| GC-carrying | exactly when `T` is; its buffer is always traced when the target has a GC binding (`target.HAS_GC`) | `language.md` §11.4 |
| Variance | invariant in `T` (stored under `ptr(T)`, and mutable access through `^v`) | `borrow-checker.md` §10.6 |
| C layout | `struct { T *data; size_t len_v; size_t cap_v; }`, one per instantiation, mangled per `language.md` §6.8 (fields are private; the names are descriptive) | §9 |

`AllocErr` (allocation failure of a `try_*` operation) is the plain struct `AllocErr { size: usize }` of `std/mem` (`mem.AllocErr`, `mem.md` §Types): `Copy`, `Send`, `Sync`, implements `Error`. It is declared in `std/mem`; `std/vec`, `std/str` and `std/map` import it.

`VecIntoIter(T)` is an owner (it owns the not-yet-yielded elements) and implements `Drop`: dropping it drops the remaining elements in reverse order and frees the buffer. `VecIter(a, T)` and `VecIterMut(a, T)` hold the borrow of the vector for `a` (§8.5: the iterator holds the borrow for the whole loop). `VecIter` is `Copy` (it is a shared view); `VecIterMut` is not.

## 4. Protocols and implementations

`std/vec` declares no protocol. It writes these implementations (all in the unit that declares `Vec`, `rules.md` H.3 place 2; the `ref(a, Vec(T))` and `mut(a, Vec(T))` rows are legal there because the head is found by peeling `ref`/`mut`). Method names are the protocol operation names of `language.md` §7.1.

```
implement(T: type) Index(Vec(T), usize, T) where Copy(T)    { const has = Vec(T).has; const get = Vec(T).get; }
implement(T: type) IndexRef(Vec(T), usize, T)               { const has = Vec(T).has; const get_ref = Vec(T).get_ref; }
implement(T: type) IndexMut(Vec(T), usize, T)               { const has = Vec(T).has; const get_mut = Vec(T).get_mut; }
implement(T: type) IndexSet(Vec(T), usize, T)               { const set = Vec(T).set; }

implement(T: type) AsSlice(Vec(T), T)                       { const as_slice = Vec(T).as_slice; }
implement(T: type) AsSliceMut(Vec(T), T)                    { const as_slice_mut = Vec(T).as_slice_mut; }

implement(T: type) PartialEq(Vec(T)) where PartialEq(T)     { const equals = Vec(T).equals; }
implement(T: type) Eq(Vec(T)) where Eq(T)                   { /* laws by assume or induction, rules.md B.9 */ }
implement(T: type) PartialOrd(Vec(T)) where PartialEq(T), PartialOrd(T) { const lt = Vec(T).lt; const le = Vec(T).le; }
implement(T: type) Ord(Vec(T)) where Ord(T)                 { /* laws by assume or induction, rules.md B.9 */ }
implement(T: type) Hash(Vec(T)) where Hash(T)               { const hash = Vec(T).hash; }   // delegates to []T; std/hash is imported

implement(T: type) IntoIter(Vec(T), VecIntoIter(T))                         { const into_iter = Vec(T).into_iter; }
implement(a: lifetime, T: type) IntoIter(ref(a, Vec(T)), VecIter(a, T))    { const into_iter = Vec(T).iter; }
implement(a: lifetime, T: type) IntoIter(mut(a, Vec(T)), VecIterMut(a, T)) { const into_iter = Vec(T).iter_mut; }
implement(T: type) Iterator(VecIntoIter(T), T)                              { const next = VecIntoIter(T).next; }
implement(a: lifetime, T: type) Iterator(VecIter(a, T), ref(a, T))         { const next = VecIter(a, T).next; }
implement(a: lifetime, T: type) Iterator(VecIterMut(a, T), mut(a, T))      { const next = VecIterMut(a, T).next; }
```

- `Index` needs `Copy(T)` because `get` returns the element by value (`language.md` §7.1: "`Index` only when `V: Copy`"); the other three need nothing.
- The index type is `usize`. `language.md` §7.1 says "a growable array takes an integer index" and §4.3 lets array indices have any integer type; the implementations above are for `usize` only.
- The `ref(a, Vec(T))` and `mut(a, Vec(T))` rows are the ones `modules-and-tooling.md` §2 assigns to `std/vec`; `rules.md` H.3 lets this unit write them because the head type is found through `ref`/`mut`.
- `AsSlice` and `AsSliceMut` give `v[lo..hi]` and `^v[lo..hi]` (§5, `language.md` §4.3). `Vec(T)` does not implement `AsStr`.
- Resulting statements: `v[i]` reads (copy) or borrows (`&v[i]`, `^v[i]`); `v[i] = e` is `IndexSet.set`; `v[i] += e` uses `IndexMut` (`language.md` §7.1); `v[i].f = e` borrows exclusively with `get_mut`. `for x in v` consumes `v` and yields `T`; `for x in &v` yields `ref(a, T)`; `for x in ^v` yields `mut(a, T)`.
- `implement Writer(Vec(u8)) { const write = Vec(u8).write_bytes; const flush = Vec(u8).flush_bytes; }` with `pub fn Vec(u8).write_bytes(self: mut(Vec(u8)), b: []u8) -> Result(usize, IoErr)` and `pub fn Vec(u8).flush_bytes(self: mut(Vec(u8))) -> Result(void, IoErr)`: `write_bytes` appends all of `b` (`try_extend_from_slice`) and returns `b.len`; an allocation failure is `Err(IoErr { kind: OutOfMemory, os: 0 })`, never a trap, and `flush_bytes` is a no-op. So `fmt.write(^v, &x)` appends text to a byte vector and `rw.write_all` works on it. Legal here by `rules.md` H.3 place 2 (head type `Vec`; `Writer` is declared in `std/rw`). There is no other `Writer(Vec(u8))`; `std/io` does not write one.
- Equality and order: the operations take `ref` operands, so `Vec(T)` implements `PartialEq`/`Eq` and `PartialOrd`/`Ord` by delegation to the slice rules of `generics.md` §4 (`equals(a, b)` is `a.as_slice() == b.as_slice()`; first differing element decides, else length), and `Hash` by delegation to `[]T` in `std/vec` (which imports `std/hash`; the hash of a `Vec(T)` equals the hash of its slice view, `hash.md`). Float elements implement only the partial pair.

## 5. Functions and methods

Unless stated, an operation does not allocate, is O(1), and cannot fail. Growth is geometric, so `push` is amortised O(1); the exact growth factor and the capacity after any operation are implementation-defined (`len <= capacity`, and `capacity` never decreases except through `shrink_to_fit`).

### 5.1 Construction

```
pub fn Vec(T: type).new() -> Vec(T);                                           // anchor: used by map.craft
pub fn Vec(T: type).with_capacity(cap: usize) -> Vec(T);                       //
pub fn Vec(T: type).try_with_capacity(cap: usize) -> Result(Vec(T), AllocErr); //
pub fn Vec(T: type).filled(n: usize, val: T) -> Vec(T) where Copy(T);           //
pub fn Vec(T: type).from_slice(s: []T) -> Vec(T) where Copy(T);                //
pub fn Vec(T: type).clone(self: ref(Vec(T))) -> Vec(T) where Copy(T);          //
pub fn Vec(T: type).clone_by(self: ref(Vec(T)), f: (ref(T)) -> T) -> Vec(T); //
```

- `new` returns an empty vector with capacity 0; `filled(n, val)` pre-allocates `n` elements once and fills them with copies of `val`.
- `with_capacity` allocates room for `cap` elements; it traps on allocation failure or when `cap * sizeof(T)` overflows `usize` (with a message naming `capacity overflow`). `try_with_capacity` returns `Err(AllocErr)` instead (`size` is `usize.max_value()` on overflow, `mem.md` §Types).
- `from_slice` and `clone` allocate `len` elements and copy bitwise. Both trap on allocation failure.
- `clone_by(f)` is the escape hatch for a non-`Copy` `T`, with no prelude `Clone` protocol: it returns a new vector of `f(&e)` for every element `e` in order, so `v.clone_by(String.clone)` works for any `T` that has a copying function. It allocates `len` elements once and calls `f` once per element; it traps on allocation failure. If `f` traps, the elements built so far are dropped. O(len) calls of `f`.

### 5.2 Size and capacity

```
pub fn Vec(T: type).len(self: ref(Vec(T))) -> usize;
pub fn Vec(T: type).is_empty(self: ref(Vec(T))) -> bool;
pub fn Vec(T: type).capacity(self: ref(Vec(T))) -> usize;
pub fn Vec(T: type).reserve(self: mut(Vec(T)), extra: usize);                  // allocates; traps on failure or overflow
pub fn Vec(T: type).try_reserve(self: mut(Vec(T)), extra: usize) -> Result(void, AllocErr);  //
pub fn Vec(T: type).shrink_to_fit(self: mut(Vec(T)));                          // may reallocate
```

`reserve` ensures `capacity >= len + extra` and is a growth: an element borrow held across it is E015 (`language.md` §11.6). The result of `try_reserve` is a `Result(void, ...)`, so a call is used as `v.try_reserve(n)?;` (`language.md` §4.3c).

### 5.3 Adding and removing elements

```
pub fn Vec(T: type).push(self: mut(Vec(T)), v: T);                              // allocates when len == cap
pub fn Vec(T: type).try_push(self: mut(Vec(T)), v: T) -> Result(void, T);       // Err(v) gives the value back
pub fn Vec(T: type).pop(self: mut(Vec(T))) -> Option(T);                        // None when empty; moves the element out, no drop
pub fn Vec(T: type).insert(self: mut(Vec(T)), idx: usize, v: T)
    requires(idx <= self.len());                                                // O(len - idx); shifts the tail right
pub fn Vec(T: type).remove(self: mut(Vec(T)), idx: usize) -> T
    requires(idx < self.len());                                                 // O(len - idx); order-preserving
pub fn Vec(T: type).swap_remove(self: mut(Vec(T)), idx: usize) -> T
    requires(idx < self.len());                                                 // O(1); moves the last element into the hole
pub fn Vec(T: type).truncate(self: mut(Vec(T)), n: usize);                      // no-op when n >= len; drops removed elements in reverse order
pub fn Vec(T: type).clear(self: mut(Vec(T)));                                   // truncate(0); keeps the buffer
pub fn Vec(T: type).append(self: mut(Vec(T)), other: mut(Vec(T)));             // moves all of other to the end; other becomes empty
pub fn Vec(T: type).extend_from_slice(self: mut(Vec(T)), s: []T) where Copy(T); //
pub fn Vec(T: type).fill(self: mut(Vec(T)), val: T) where Copy(T);              // overwrites existing elements [0..len)
pub fn Vec(T: type).resize(self: mut(Vec(T)), n: usize, fill: T) where Copy(T); // grows with copies of fill, or truncates
```

- `push`, `try_push`, `insert`, `append`, `extend_from_slice`, `resize` may grow the buffer: they need `^v` and are E001 while any borrow of an element or slice of `v` is live, reported as E015 when the borrow conflicts with the growth call (`language.md` §11.6).
- `push` traps on allocation failure (`box` behaviour, `language.md` §11.2). `try_push` never traps for allocation; it hands the element back so no owner is lost (the convention of `try_box`).
- `fill` overwrites every existing element with `val` without changing length or capacity.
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

`get`, `get_ref` and `get_mut` carry the `requires` of the protocol; failing it is the bounds-check trap `index out of bounds`. `set` has no `requires` (`language.md` §7.1) and bounds-checks like the prelude array implementation: `key >= len` traps. `set` never grows the vector; it replaces an existing element (assignment drops the old value). Appending is `push`.

Checked, non-trapping access ():

```
pub fn Vec(T: type).at(a: lifetime, self: ref(a, Vec(T)), idx: usize) -> Option(ref(a, T));
pub fn Vec(T: type).at_mut(a: lifetime, self: mut(a, Vec(T)), idx: usize) -> Option(mut(a, T));
pub fn Vec(T: type).first(a: lifetime, self: ref(a, Vec(T))) -> Option(ref(a, T));
pub fn Vec(T: type).last(a: lifetime, self: ref(a, Vec(T))) -> Option(ref(a, T));
pub fn Vec(T: type).last_mut(a: lifetime, self: mut(a, Vec(T))) -> Option(mut(a, T));
pub fn Vec(T: type).swap(self: mut(Vec(T)), i: usize, j: usize)
    requires(i < self.len() && j < self.len());                                // exchanges two elements; i == j is a no-op
```

These are the "lookup that reports absence without trapping" that `language.md` §7.1 assigns to the library. (`Vec.swap` is a method, so it may reuse the prelude name `swap`; `v.swap(i, j)` is the method, the prelude `swap(a, b)` exchanges two borrows.)

### 5.5 Views

```
pub fn Vec(T: type).as_slice(a: lifetime, self: ref(a, Vec(T))) -> slice(a, T);          // shared view of [0, len)
pub fn Vec(T: type).as_slice_mut(a: lifetime, self: mut(a, Vec(T))) -> slice_mut(a, T); // exclusive view of [0, len); AsSliceMut
```

The slice is a shared (resp. exclusive) borrow of the vector for `a`: while it is live, growth, `pop`, `clear` and every other `^v` operation is E001/E015 (`borrow-checker.md` §10.4). Both are O(1) and return a slice whose length is the current `len`. Range indexing `v[lo..hi]`, `^v[lo..hi]`, `v[..]` is used on vectors by the anchored examples (`spec/errors.md` §2.3, `examples/json_rpc/json_rpc.craft`); it means `Vec.as_slice(&v)[lo..hi]` and `Vec.as_slice_mut(^v)[lo..hi]` by the `AsSlice`/`AsSliceMut` rule (`language.md` §4.3). `raw_ptr(v.as_slice())` gives the element pointer (`language.md` §13.1).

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

### 5.7 Raw access ()

```
pub unsafe fn Vec(T: type).from_raw_parts(p: ptr(T), len: usize, cap: usize) -> Vec(T);
pub unsafe fn Vec(T: type).set_len(self: mut(Vec(T)), n: usize);
pub fn Vec(T: type).into_raw_parts(self: Vec(T)) -> (ptr(T), usize, usize);
```

For `std/str`, `std/io` and FFI. `from_raw_parts` requires that `p` came from `into_raw_parts` of a `Vec(T)` (same allocator mechanism, `cap` unchanged) or is null with `cap == 0`; `set_len` requires `n <= capacity` and that elements `[0, n)` are initialised. `into_raw_parts` is safe: it only gives up ownership (the buffer leaks unless it is reassembled).

### 5.8 Equality, order and hash ()

The functions bound by the `PartialEq`, `PartialOrd` and `Hash` implementations of §4 are qualified associated functions with the protocols' operand shapes (`ref` operands, lifetimes elided independently), not `self` methods:

```
pub fn Vec(T: type).equals(a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T);
pub fn Vec(T: type).lt(a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T), PartialOrd(T);
pub fn Vec(T: type).le(a: ref(Vec(T)), b: ref(Vec(T))) -> bool where PartialEq(T), PartialOrd(T);
pub fn Vec(T: type).hash(H: type, x: ref(Vec(T)), h: mut(H)) where Hash(T), Hasher(H); // writes as_slice() (length first, then the elements), the owner/view invariant of hash.md
```

## 6. Errors

- `AllocErr` (`std/mem`): returned by `try_with_capacity` and `try_reserve`.
- Traps (`language.md` §14.4): index out of bounds (`get*`, `set`), a failed `requires` (`insert`, `remove`, `swap_remove`, `swap`), allocation failure of the non-`try_` growth operations, and `capacity overflow` (trapped with a message naming the clause).
- Diagnostics raised by misuse: E001 (a `^v` operation while a borrow is live), E015 (the same, naming the growth call), E505 (`v[i]` read of a non-`Copy` `T` with no `IndexRef` use, `get` of a non-`Copy` element, `Index` without `Copy(T)`), E002 (use of `v` after `for x in v` consumed it, or after a `push`'s argument moved), E013 (a `Vec(T)` of any `T` inside `gc(...)`, because `Vec` needs a drop), E320 (a `Vec` element or value in an arena allocation).

## 7. Safety

- `unsafe` surface: the buffer is a raw `ptr(T)`; `std/vec` is written with `unsafe` (`memory.md` §2a). The public API is safe except `from_raw_parts` and `set_len` (§5.7).
- Invariants relied on: `len <= cap`; elements `[0, len)` are initialised and exclusively owned; `ptr` is null exactly when `cap == 0`; elements are never duplicated by growth (bitwise move, no drop); no element is dropped twice (`pop`/`remove` move out).
- Growth moves elements bitwise and never drops them (`memory.md` §2a); the borrow checker is what keeps a stale `ref(a, T)` from surviving it (E015).
- `unsafe implement Send/Sync` lines of §3 assert thread safety exactly when `T` has it.
- A trap inside `drop` of an element aborts (`language.md` §9.8), so no half-dropped vector is observable.

## 8. C lowering and platform

- `Vec(T)` lowers to `struct { T *data; size_t len_v; size_t cap_v; }`; the instantiation is emitted per unit (`generics.md` §1).
- Buffer allocation uses the runtime wrappers `sc_rt_alloc`, `sc_rt_realloc` and `sc_rt_free` (`language.md` §11.2; reallocation preserves the bytes, which is the bitwise move of §5.3) when no GC binding is selected. When the target has a GC binding (`target.HAS_GC`), allocation uses the binding's traced uncollectable storage (`sc_gc_try_alloc_traced`), reallocation copies the bytes into a new traced block and frees the old one, and release uses `sc_gc_free_traced` (`language.md` §11.4, `memory.md` §2a). The choice follows the selected GC binding rather than the element type, so a `Vec(T)` of a GC-carrying `T` is traced.
- A `[0]T` or field-less struct element is stored with its one-byte size (`language.md` §4.3, §4.3a), so no zero-size allocation occurs. The growth and allocation size arithmetic uses the language form `sizeof(T)` (`language.md` §7.1), lowered per instantiation to the C `sizeof`.
- **`Vec(void)`.** `sizeof(void)` is 0 (the constant 0, never C `sizeof(void)`), so `Vec(void)` is the one element type whose buffer has no bytes: it never allocates (`ptr` stays null whatever `cap` is, the null-exactly-when-`cap == 0` invariant of §7 does not apply to it), `len` only counts, `capacity`/`reserve`/`try_reserve`/`shrink_to_fit` track `cap` without calling the allocator, and `cap * sizeof(T)` is 0 so no zero-size request reaches the allocator.
- Indexing lowers to a bounds check against `len` followed by `ptr[i]`; `--f-disable-boundscheck` removes it (`language.md` §4.3).
- Freestanding: usable wherever an allocator is linked (tier 2); the `try_*` operations are the way to report allocation failure there.

## 9. Examples

```
include(std/vec.craft);                  // Vec unqualified, as used below
use text = include(std/str.craft);       // text.String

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

fn grow_safely(v: mut(Vec(text.String))) -> usize {
    const first = v.first();          // shared borrow of *v
    // v.push(text.String.new());     // E015: growth while `first` is live
    return v.len();
}
```
