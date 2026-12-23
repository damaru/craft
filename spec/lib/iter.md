# `std/iter` — Iterator Adapters and Consumers

`std/iter` provides lazy adapters and eager consumers over the prelude
protocols `Iterator(I, T)` and `IntoIter(C, I)`. Import with:

```craft
use iter = include(std/iter.craft);
```

Adapters take any iterator value directly (`v.iter()`, `container.into_iter()`,
another adapter). Each adapter stores its upstream iterator by value, implements
`Iterator` (and an identity `IntoIter`), and allocates nothing.

## Adapters

| Function | Result item | Notes |
|---|---|---|
| `enumerate(it)` | `(usize, T)` | zero-based index |
| `map(it, f)` | `U` | `f: (T) -> U` |
| `filter(it, pred)` | `T` | `pred: (T) -> bool`, requires `Copy(T)` |
| `filter_map(it, f)` | `U` | `f: (T) -> Option(U)`, requires `Copy(T)` |
| `take(it, n)` | `T` | at most `n` items |
| `skip(it, n)` | `T` | discards up to `n` items |
| `chain(a, b)` | `T` | `a`, `b` both yield `T` |
| `zip(a, b)` | `(AT, BT)` | stops at the shorter side |

Function arguments are plain function pointers (`(T) -> U`, `(T) -> bool`);
capture-free closures coerce to that type.

## Consumers

| Function | Result |
|---|---|
| `count(it)` | `usize` |
| `fold(it, init, f)` | accumulator; `f: (Acc, T) -> Acc`, requires `Copy(T)` |
| `any(it, pred)` | `bool`; `pred: (T) -> bool`, requires `Copy(T)` |
| `all(it, pred)` | `bool`; `pred: (T) -> bool`, requires `Copy(T)` |
| `find(it, pred)` | `Option(T)`; `pred: (T) -> bool`, requires `Copy(T)` |
| `collect_vec(it)` | `Vec(T)` |

## Iterator coverage

The core iterator types implement `Iterator` directly, so they work in both
`for` loops and `std/iter` adapters:

- `Vec(T)`: `v.iter()` (`VecIter`, yields `&T`), `v.iter_mut()`
  (`VecIterMut`, yields `^T`), `v.into_iter()` (`VecIntoIter`, yields `T` when
  `Copy(T)`); `&Vec(T)` implements `IntoIter`, so `for x in &v` works.
- Slices: `slice.iter(s)` / `slice.iter_mut(s)`, plus `IntoIter(slice(a, T),
  SliceIter(a, T))` and the mutable counterpart.
- Strings: `text.bytes(s)`, `text.chars(s)`, `text.lines(s)`,
  `text.split(s, sep)`; `String.bytes()`, `.chars()`, `.lines()`, `.split()`.
- `io.BufReader.lines()` yields `Result(String, rw.IoErr)` as an `Iterator`.
- `fs.ReadDir` implements `Iterator` yielding `Result(DirEntry, rw.IoErr)`.
- `&HashMap` / `&Set` and their `MapIter`, `MapKeys`, `MapValues`, `SetIter`
  iterators.

`for` itself also supports the same irrefutable binder patterns as `const`/`var`:
`for (k, v) in &map { ... }`, `for Point { x, y } in points { ... }`, and
`for _ in 0..n { ... }`.
