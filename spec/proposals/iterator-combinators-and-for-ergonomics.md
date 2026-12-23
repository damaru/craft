# Proposal: First-Class `Iterator` Combinators, `std` Coverage, and `for` Pattern Ergonomics

Status: **Implemented** (Stage 1–3). Adapters live in `compiler/std/iter.craft` and accept any value implementing `Iterator(I, T)`; container callers use `container.iter()` or `container.into_iter()`.
Amends/relates: `spec/grammar.md` §2.7 (`for_stmt`), `spec/language.md` §8.5, `spec/stdlib.md`, `spec/lib/iter.md`, `compiler/std/iter.craft`, `compiler/std/{vec,map,str,slice,fs,io,utf8}.craft`.
Motivation: Craft already defines `Iterator(I, out T)` and `IntoIter(C, out I)` in `compiler/prelude/reqs.craft` and desugars `for x in expr` through them in `sema/sugar_for.c`. However, everyday iteration is still limited by three gaps: `for` only accepts a single `ident` (no tuple/struct destructuring), there is no `std/iter` adapter/combinator library, and several core `std` types lack `IntoIter`/`Iterator` implementations.

---

## 1. Problem

1. **No pattern destructuring in `for` loops:**  
   `spec/grammar.md` §2.7 restricts `for` to `for ident in expr`:
   ```craft
   for entry in &map {
       const (k, v) = entry; // extra line required on every map loop
   }
   ```
   Whereas `let_stmt` already supports irrefutable `binder` patterns (`(k, v)`, `Point { x, y }`, `_`).
2. **No `std/iter` combinators:**  
   `Vec`, `HashMap`, `Set`, and `Dyn` implement `Iterator`/`IntoIter`, but users have no reusable `enumerate`, `zip`, `map`, `filter`, `take`, `skip`, `chain`, `fold`, `find`, `any`, `all`, `count`, or `collect`.
3. **Incomplete `std` iterator coverage:**  
   Slices (`[]T`, `^[]T`), `str` (`chars`, `bytes`, `lines`, `split`), `String`, `BufReader.lines()`, and `fs.read_dir()` should all plug seamlessly into `for ... in ...`.

---

## 2. Proposed Changes

### 2.1 Irrefutable `binder` Patterns in `for` Loops (`spec/grammar.md` §2.7)

Change `for_stmt` from `ident` to `binder` (the exact same `binder` production used by `let_stmt`):

```ebnf
for_stmt = "for" binder "in" ( range | cond_expr ) [ decreases ] block ;
```

Examples:
```craft
for (k, v) in &scores {
    io.println(k, "=", v);
}
for (i, item) in iter.enumerate(&items) {
    ...
}
for _ in 0..retries {
    ...
}
```

- **Semantics:** Desugars `for PAT in iter { body }` into binding `const PAT = val;` on each `Some(val)` arm (reusing existing irrefutable binder checking `E300` from `sema/stmt.c`).
- **Backwards compatibility:** 100% backwards-compatible (`ident` is a valid `binder`).

### 2.2 Standard Iterator Combinators (`compiler/std/iter.craft`)

Provide zero-allocation lazy iterator adapters over any `I` implementing `Iterator(I, T)`:

- **Adapters (lazy structs implementing `Iterator` + `IntoIter`):**
  - `iter.enumerate(it)` -> yields `(usize, T)`
  - `iter.zip(a, b)` -> yields `(A, B)`
  - `iter.take(it, n: usize)` / `iter.skip(it, n: usize)`
  - `iter.chain(a, b)`
  - `iter.map(it, f)` / `iter.filter(it, pred)` / `iter.filter_map(it, f)`
- **Consumers (eager functions):**
  - `iter.count(it) -> usize`
  - `iter.fold(it, init, f) -> Acc`
  - `iter.any(it, pred) -> bool` / `iter.all(it, pred) -> bool`
  - `iter.find(it, pred) -> Option(T)`
  - `iter.collect_vec(it) -> Vec(T)`
- **Optional extension requirements:**
  - `DoubleEndedIterator(I, out T)` (`next_back`) -> enables `iter.rev(it)`.
  - `ExactSizeIterator(I)` (`len`) -> enables pre-sized `collect_vec` with a single allocation.

### 2.3 Complete `std` Iterable Coverage

Ensure consistent `IntoIter` / `Iterator` implementations across `compiler/std/`:
- `[]T` and `^[]T` (borrowed slice iterators yielding `&T` / `^T`),
- `&Vec(T)`, `^Vec(T)`, `Vec(T)` (verify all three work directly in `for x in ...`),
- `str.bytes()`, `str.chars()` (UTF-8 scalar iterator), `str.lines()`, `str.split(sep)`,
- `BufReader.lines()` (yielding `Result(String, IoErr)`),
- `fs.read_dir(path)` (yielding `Result(DirEntry, IoErr)`).

---

## 3. Staged Delivery

1. **Stage 1 — `for binder in ...`:** Update `parse_loop.c`, `ast.h` (`NK_FOR_IN` binder slot), `sema/sugar_for.c`, and `sir/build_for.c`; add conformance tests for tuple/struct/wildcard `for` destructuring.
2. **Stage 2 — `std/iter.craft` Core:** Implement `enumerate`, `zip`, `take`, `skip`, `chain`, `count`, `fold`, `any`, `all`, `find`, `collect_vec` + `map`/`filter`.
3. **Stage 3 — `std` Coverage:** Add `str`/`BufReader`/`fs` iterators and end-to-end `run` tests under ASan/UBSan.
