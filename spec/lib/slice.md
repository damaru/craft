# std/slice: generic algorithms over slices

Date: 2026-12-05
Status: Candidate (proposal; this file is the only specification)
Tier: 1 (freestanding)
Anchor: none (the slice types themselves are anchored in `spec/language.md` §4.3; operator requirements in `spec/generics.md` §4)
Depends on: none
Replaces: `<stdlib.h>` `qsort`, `bsearch`; the search and reorder parts of `<string.h>` that are not byte copies (`memcpy`, `memset`, `memmove` belong to `std/mem`)

## Purpose and scope

`std/slice` provides type-safe, allocation-free algorithms over `[]T` (`slice(a, T)`) and `^[]T` (`slice_mut(a, T)`): sorting, searching, reversing, rotating, comparing and splitting. Every function works in place on the caller's storage and needs no heap, so the module is usable on freestanding targets.

Not in this module:
- `copy`, `fill`, `zero` and other bulk byte or element moves are `std/mem` (`spec/stdlib.md` §2).
- Growable containers (`Vec(T)`) and their `as_slice` / `as_slice_mut` views are `std/vec`.
- Text-specific helpers (`split`, `trim_ascii`, `find` on `str`) are `std/str`.
- Iterator adapters (`map`, `filter`, ...) are not provided; SafeC has only the `Iterator` requirement (`spec/language.md` §8.5).
- A function with the name of a prelude builtin is never declared here: element exchange is `swap_at`, not `swap`.

## Import

```
use slice = include(std/slice.sc);
```

After the import, every `pub` name below is reached qualified: `slice.sort(...)`, `slice.Chunks(a, T)`. Nothing is added to the unqualified scope.

## Types

```
pub struct Chunks(a: lifetime, T: type)  { rest: slice(a, T), size: usize }
pub struct Windows(a: lifetime, T: type) { rest: slice(a, T), size: usize }
```

- Both are iterators over shared sub-slices (`slice(a, T)`) of the slice they were made from; fields are private.
- `Copy` (structural: `slice(a, T)` and `usize` are `Copy`, `language.md` §9.8, not marked `pragma(no_copy)`); copying an iterator forks it. **Iterators are `Copy` (B18, L-utf8-2):** `for c in it { ... }` iterates a **copy** of `it` and leaves `it` unchanged, after the loop and after a `break` alike. To resume where a loop stopped, drive the iterator by hand, `match it.next() { Some(c) => { ... } None => { ... } }` in a `while true` loop, which advances `it` itself. `for c in ^it` advances `it` in place (Q185: the prelude's forwarding `Iterator(mut(a, I), T)` satisfaction, `language.md` §8.5; `it` must be a `var`), so a loop can stop and resume. Iterators stay `Copy` and are not marked `pragma(no_copy)` (Q184), and no iterator type declares its own `mut`-forwarding satisfaction (E506 by overlap). The same holds for `Utf8Chars` (`utf8.md`) and the other iterators of the library. Not `Zeroable`-constructible by users (private fields); not `Drop`; not owners; not GC-carrying.
- `Send` when `T: Sync`, `Sync` when `T: Sync` (structural, `spec/concurrency.md` §3). Covariant in `a` and `T` (`spec/generics.md` §2).
- C layout: a plain struct holding the slice struct (`{ T *ptr; size_t len; }`) and a `size_t`, emitted per instantiation (Q71).

There is no `Ordering` type: comparisons are expressed by the boolean `lt`/`le` of `PartialOrd`/`Ord` or by a boolean comparator (Q94).

## Requirements

None declared. The module is generic over the prelude requirements `PartialEq(T)`, `PartialOrd(T)`, `Ord(T)` and over closures (`spec/generics.md` §4).

Satisfactions provided:

```
satisfy(a: lifetime, T: type) Iterator(Chunks(a, T), slice(a, T))  { const next = Chunks.next; }
satisfy(a: lifetime, T: type) Iterator(Windows(a, T), slice(a, T)) { const next = Windows.next; }
```

so `for c in slice.chunks(xs[..], 4) { ... }` works (`spec/language.md` §8.5). `Iterator` has no laws, so there is nothing to discharge.

## Conventions used below

- **Elements are never copied.** Reordering functions exchange elements with the semantics of the prelude `swap`, so `T` needs no `Copy` and a move-only `T` (an `own(U)`, a `String`) is sorted correctly; no element is duplicated or dropped.
- **Comparisons through operators.** `where Ord(T)` bodies use `<`, `<=`, `>`, `>=`, `==` which bind to `lt`, `le` and `equals` (`spec/generics.md` §4). The operators borrow their operands (Q140), so the functions never move an element into a comparison (L-slice-1).
- **Floats.** `f32` and `f64` satisfy only `PartialEq` and `PartialOrd`, so `sort`, `lower_bound`, `binary_search`, `is_sorted` reject them with E505. Use the `_by` forms with `f64.total_lt` (`spec/generics.md` §4).
- **Comparators** have type `&((&T, &T) -> bool)` (a shared closure, `spec/language.md` §4.6, §9.5). `less(x, y)` must be a strict weak order: irreflexive, transitive, and with transitive incomparability. A comparator that is not one is not undefined behaviour: the algorithms still terminate, never read or write out of range, and leave a permutation of the input, but the order of the result is then unspecified.
- **Predicates** have type `&((&T) -> bool)`.
- **Traps.** A function traps (`spec/language.md` §14.4) exactly where a `requires` clause is written; the clause is discharged statically when the judgment of `spec/rules.md` C.3a can, otherwise checked at run time.
- **Allocation.** No function allocates. Stack use is `O(log n)` for the recursive algorithms.

## Functions

### Access

```
pub fn first(T: type, a: lifetime, s: slice(a, T)) -> Option(ref(a, T))
pub fn last(T: type, a: lifetime, s: slice(a, T)) -> Option(ref(a, T))
pub fn get(T: type, a: lifetime, s: slice(a, T), i: usize) -> Option(ref(a, T))
pub fn get_mut(T: type, a: lifetime, s: slice_mut(a, T), i: usize) -> Option(mut(a, T))
```

`get` and `get_mut` are the non-trapping form of `s[i]`: `None` when `i >= s.len`. `first` is `get(s, 0)`, `last` is `get(s, s.len - 1)` (and `None` for an empty slice). `get_mut` consumes `s`; pass `^s[..]` or an existing `slice_mut` place (implicit reborrow, `spec/language.md` §9.8). O(1).

```
pub fn split_at(T: type, a: lifetime, s: slice(a, T), mid: usize) -> (slice(a, T), slice(a, T))
    requires(mid <= s.len)
pub fn split_at_mut(T: type, a: lifetime, s: slice_mut(a, T), mid: usize) -> (slice_mut(a, T), slice_mut(a, T))
    requires(mid <= s.len)
```

The two results cover `s[..mid]` and `s[mid..]`. For `split_at_mut` the two views are disjoint, which is why it is a library function (two overlapping `^s[..]` borrows are E001). Traps if `mid > s.len`. O(1).

```
pub fn chunks_mut(T: type, a: lifetime, s: slice_mut(a, T), n: usize) -> ChunksMut(a, T)      // (Q205)
pub fn par_chunks(T: type, a: lifetime, s: slice_mut(a, T), n: usize) -> ChunksMut(a, T)      // (Q205)
```

`chunks_mut` yields disjoint `slice_mut(a, T)` chunks of `n` elements (the last may be shorter); traps if `n == 0`. `par_chunks` yields the same chunks for use by tasks: each chunk is `Send` when `T` is, so a `scope` may `start` one task per chunk (`spec/concurrency.md` §2). Both rest on the range-disjointness contract of `spec/memory.md` §3, as `split_at_mut` does. Promoted from L-slice-5.

### Searching

```
pub fn contains(T: type, s: []T, x: &T) -> bool where PartialEq(T)
pub fn find(T: type, s: []T, x: &T) -> Option(usize) where PartialEq(T)
pub fn rfind(T: type, s: []T, x: &T) -> Option(usize) where PartialEq(T)
pub fn find_by(T: type, s: []T, pred: &((&T) -> bool)) -> Option(usize)
pub fn count(T: type, s: []T, x: &T) -> usize where PartialEq(T)
```

`find` returns the lowest index `i` with `s[i] == *x`, `rfind` the highest, `None` when there is none; `contains` is `find(..).is_some()`; `count` is the number of equal elements. `find_by` is the lowest index at which `pred` is true. Each is O(n) comparisons, evaluated in index order (`rfind` in reverse), and stops at the first hit. NaN compares unequal to everything, so `find(f64, ...)` never finds a NaN.

```
pub fn lower_bound(T: type, s: []T, x: &T) -> usize where Ord(T)
pub fn upper_bound(T: type, s: []T, x: &T) -> usize where Ord(T)
pub fn binary_search(T: type, s: []T, x: &T) -> Result(usize, usize) where Ord(T)
pub fn partition_point(T: type, s: []T, pred: &((&T) -> bool)) -> usize
```

These assume `s` is sorted ascending by `Ord(T)` (for `partition_point`: `pred` is true for a prefix of `s` and false after it). That is not checked; on unsorted input the result is some index in `0..=s.len` and nothing traps.
- `lower_bound`: the first index `i` such that `!(s[i] < *x)`, or `s.len`.
- `upper_bound`: the first index `i` such that `*x < s[i]`, or `s.len`.
- `binary_search`: `Ok(i)` with `i = lower_bound(s, x)` when `i < s.len` and `!(*x < s[i])` (the first equal element, so the result is deterministic with duplicates); otherwise `Err(i)`, the index at which `x` could be inserted keeping the order.
- `partition_point`: the first index at which `pred` is false, or `s.len`.

O(log n) comparisons (predicate calls for `partition_point`), no allocation. `binary_search` replaces `bsearch` without the untyped pointer result.

### Comparing

```
pub fn elems_equal(T: type, a: []T, b: []T) -> bool where PartialEq(T)
pub fn starts_with(T: type, s: []T, prefix: []T) -> bool where PartialEq(T)
pub fn ends_with(T: type, s: []T, suffix: []T) -> bool where PartialEq(T)
pub fn is_sorted(T: type, s: []T) -> bool where Ord(T)
pub fn is_sorted_by(T: type, s: []T, less: &((&T, &T) -> bool)) -> bool
```

`a == b` on slices is the prelude's element-wise `PartialEq` (Q140, `spec/generics.md` §4); `elems_equal` is the same test as a named function (for use as a function value or in a generic body that wants no operator), and is true when the lengths are equal and every pair is equal (length check first, then in index order, stopping at the first difference). `is_sorted` is true when no `s[i + 1] < s[i]`; `is_sorted_by` when no `less(s[i + 1], s[i])` (true for fewer than two elements). O(n).

### Reordering

```
pub fn swap_at(T: type, s: ^[]T, i: usize, j: usize) requires(i < s.len && j < s.len)
pub fn reverse(T: type, s: ^[]T)
pub fn rotate_left(T: type, s: ^[]T, k: usize) requires(k <= s.len)
pub fn rotate_right(T: type, s: ^[]T, k: usize) requires(k <= s.len)
```

`swap_at` exchanges two elements (a no-op when `i == j`); it is the safe, checked way to hold two elements of one slice at once. `reverse` reverses in place. `rotate_left(s, k)` moves `s[k]` to index 0 and `s[0]` to index `s.len - k` (the element at index `i` ends at `(i + s.len - k) % s.len`); `rotate_right(s, k)` is `rotate_left(s, s.len - k)`. Rotation is three reversals: O(n) moves, O(1) space. Traps on the stated precondition.

### Sorting

```
pub fn sort(T: type, s: ^[]T) where Ord(T)
pub fn sort_by(T: type, s: ^[]T, less: &((&T, &T) -> bool))
pub fn sort_stable(T: type, s: ^[]T) where Ord(T)
pub fn sort_stable_by(T: type, s: ^[]T, less: &((&T, &T) -> bool))
```

Postcondition (all four): `s` is a permutation of its input, and `is_sorted(s)` (resp. `is_sorted_by(s, less)`) holds. The stable forms additionally keep the original relative order of elements that compare equal (neither `less(x, y)` nor `less(y, x)`); the others do not specify it, but are deterministic: the same input and comparator give the same result on every target and every run of one libsafec version.
- `sort`, `sort_by`: introsort. Quicksort with median-of-three pivot, recursion on the smaller side first and an explicit depth limit of `2 * floor(log2 n)` after which the range is finished with heapsort; ranges of at most 16 elements use insertion sort. `O(n log n)` comparisons and moves in the worst case, `O(log n)` stack, no heap. Works for move-only `T`.
- `sort_stable`, `sort_stable_by`: insertion-sorted runs merged in place with SymMerge (rotation based). `O(n log n)` comparisons, `O(n log^2 n)` moves, `O(log n)` stack, no heap. Chosen so that stable sorting needs no allocator on Tier 1.
- Comparisons are made through borrows of elements in the slice; the comparator never sees a moved-out or half-built element. A comparator that traps ends the program (`spec/language.md` §14.4); nothing is left to clean up because no owner is ever outside the slice while `less` runs.
- Sorting an empty or one-element slice does nothing and never calls the comparator.

The sortedness postcondition cannot be written as an `ensures` clause: `old(x)` needs a `Copy` `mut` parameter and a `slice_mut` is not `Copy` (`spec/rules.md` B.4). It is stated here and checked by the module's own tests; L-slice-4.

### Splitting into pieces

```
pub fn chunks(T: type, a: lifetime, s: slice(a, T), size: usize) -> Chunks(a, T) requires(size > 0)
pub fn windows(T: type, a: lifetime, s: slice(a, T), size: usize) -> Windows(a, T) requires(size > 0)
pub fn Chunks(a: lifetime, T: type).next(self: ^Chunks(a, T)) -> Option(slice(a, T))
pub fn Windows(a: lifetime, T: type).next(self: ^Windows(a, T)) -> Option(slice(a, T))
```

`chunks` yields consecutive non-overlapping sub-slices of `size` elements; the last may be shorter; an empty `s` yields nothing. `windows` yields every sub-slice of exactly `size` consecutive elements, overlapping, starting at each index; it yields nothing when `s.len < size`. Both trap when `size == 0`. `next` is O(1). The yielded slices borrow from the source with lifetime `a`, not from the iterator.

## Errors

None. The module defines no error type: absence is `Option`, a search miss is `Result(usize, usize)` carrying the insertion point (not an error in the sense of `spec/errors.md` §3), and contract violations trap.

Diagnostics raised by misuse: E505 (`Ord(T)` or `PartialEq(T)` unsatisfied, e.g. sorting `f64` or a struct without a satisfaction), E300 (comparator of the wrong type), E001 (two exclusive views of one slice; use `split_at_mut`), E016 (a capturing literal passed where a plain function pointer is expected; comparators are closures, so this does not arise for `&((..) -> bool)`).

## Safety

All public functions are safe. The implementation uses `unsafe` only to exchange two distinct elements of one slice (`get_unchecked_mut` on two indices proven distinct and in range) and to build the disjoint halves of `split_at_mut` from one `slice_mut`. Invariants the safe API relies on:
- every reordering step is a swap of two in-range, distinct positions, so the slice always holds each original element exactly once, even if the comparator is inconsistent;
- the comparator is called only with borrows of elements that are in the slice at that moment;
- `split_at_mut` returns ranges `[0, mid)` and `[mid, len)` of one allocation, never overlapping, tied to the lifetime `a` of the input view.

No `unsafe satisfy`.

## C lowering and platform

- Every instantiation is a `static` C function in each unit that uses it (`spec/generics.md` §1, Q71). There is no call to `qsort` or `bsearch`: those take an untyped `void *` comparator, are unstable, and their complexity is not specified by C99.
- Bounds: all indexing in the implementation is either checked or in range by construction; `--f-disable-boundscheck` removes only the checked ones (`spec/language.md` §4.3), and the algorithms stay correct for valid input.
- Freestanding: only C99 language features and no library functions; recursion depth is `O(log n)`.
- Not cancellation points (no blocking).

## Examples

```
use slice = include(std/slice.sc);

fn main() -> i32 {
    var xs = [9, 3, 7, 3, 1, 5];
    slice.sort(^xs[..]);                          // 1 3 3 5 7 9
    const at = slice.binary_search(xs[..], &3);   // Ok(1): the first 3
    const pos = at or 0;
    const ins = slice.lower_bound(xs[..], &6);    // 4

    var fs = [2.5, 1.0, 0.5];
    const lt = (a: &f64, b: &f64) => f64.total_lt(*a, *b);
    slice.sort_by(^fs[..], &lt);                  // floats need an explicit order

    for c in slice.chunks(xs[..], 4) { /* [1 3 3 5], [7 9] */ }
    return (pos + ins) as i32;
}
```

## Open questions

- **L-slice-1** **Resolved (Q140):** `PartialEq.equals`, `PartialOrd.lt` and `le` take `ref(T)` operands and the operators lower as `equals(&a, &b)`, `lt(&a, &b)` (`spec/generics.md` §4, `language.md` §7.1), so a comparison never consumes a move-only `T`.
- **L-slice-2.** **Resolved (group C):** shared comparators only in v1; literal-passing is settled in `language.md` §7.6. Comparator and predicate kind: `&((&T, &T) -> bool)` is a shared closure, so a comparator cannot count calls or cache. Options: also offer `^((..) -> bool)` variants (`sort_by_mut`), or accept only `&`. Also open: how a closure literal is supplied (a `const` function literal and `&lt`, as in the example, versus passing the literal directly). Recommendation: shared only in v1; settle literal-passing in `spec/language.md` §7.6.
- **L-slice-3.** **Resolved (group C):** order of equal elements unspecified; the stable forms are the portable choice. Normative algorithm for `sort`. Leaving the order of equal elements unspecified-but-deterministic allows better algorithms later but lets programs depend on it by accident. Recommendation: keep unspecified, and state that the stable forms are the only portable choice.
- **L-slice-4.** **Resolved (group C):** postconditions as per-type laws in the module's test file. Postconditions for in-place algorithms. `ensures` cannot express "sorted permutation" for `slice_mut` (no `old` on non-`Copy` parameters). Options: allow `old` on `slice_mut` views as a read-only snapshot in proofs only; or provide laws over arrays (`law sort_sorted(xs: [N]i32)`, `by test`). Recommendation: per-type laws in the module's test file.
- **L-slice-5.** Deferred: `sort_by_key`, `chunks_mut`, `split_first`, `retain`/`dedup` (need `Vec`), `select_nth`, `concat`/`join` (need allocation, belong in `std/vec`), generic `min_elem`/`max_elem`. **Resolved (Q179):** the integer helpers have their home (the prelude integer methods and `std/num`); the numeric slice helpers (`sum`, `min_elem`/`max_elem` over integers) need a numeric requirement with operations (group C item C26), and the rest of the list stays deferred (group C3).
- **L-slice-6.** **Resolved (group C):** iterators yield `slice(a, T)` values. Whether `chunks` / `windows` should yield `ref`-typed items or plain `[]T` values: `slice(a, T)` is `Copy`, so plain values are used here; confirm that `for c in it` binds `c: slice(a, T)` without a further borrow.
