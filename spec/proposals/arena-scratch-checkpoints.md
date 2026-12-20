# Proposal: Borrow-Checked Scratch Checkpoints for `std/arena`

Status: **Adopted and implemented (2026-12-20)** — `Scratch(a)` and `Arena.checkpoint()` implemented in `compiler/std/arena.sc`.
Amends: `spec/lib/arena.md` (§Types, §Functions and methods); `spec/memory.md` §1.
Source: Pomarlang `mem::Arena` `temp_begin()` / `temp_end()` (`research-docs/pomar.md` §3.2), classic scratch-arena patterns.

---

## 1. Problem

`std/arena` (`spec/lib/arena.md`) currently supports allocating into an `Arena` and resetting the **entire** arena via `arena.reset()`.

In parsers, compilers, request handlers, and frame-based simulations, a common pattern is:
1. Allocate long-lived data into `arena` (e.g., parsed AST nodes or scene objects).
2. Inside a loop, allocate temporary scratch buffers (e.g., intermediate token slices, formatted keys, path joins) that are discarded at the end of each iteration — **without** discarding the long-lived data from step 1 and **without** allocating a second OS-backed `Arena`.

Today, calling `arena.reset()` inside the loop is impossible (it would either destroy the long-lived allocations or fail with **E001** because they are still borrowed). Creating a separate `Arena.new(...)` per iteration defeats the point of avoiding heap/OS allocations in hot loops.

---

## 2. Design

Add a borrow-checked **`Scratch(a)`** guard type and a `checkpoint()` method to `std/arena`:

```safec
pub struct Scratch(a: lifetime) {
    /* private: arena: mut(a, Arena), saved_chunk, saved_cursor, saved_used */
}
```

### 2.1 API

```safec
pub fn Arena.checkpoint(a: lifetime, self: mut(a, Arena)) -> Scratch(a);

pub fn Scratch(a: lifetime).alloc(T: type, b: lifetime, self: ref(b, Scratch(a)), val: T) -> mut(b, T);
pub fn Scratch(a: lifetime).alloc_slice(T: type, b: lifetime, self: ref(b, Scratch(a)), n: usize) -> slice_mut(b, T)
    where Zeroable(T);
pub fn Scratch(a: lifetime).try_alloc(T: type, b: lifetime, self: ref(b, Scratch(a)), val: T) -> Result(mut(b, T), T);
pub fn Scratch(a: lifetime).try_alloc_slice(T: type, b: lifetime, self: ref(b, Scratch(a)), n: usize) -> Option(slice_mut(b, T))
    where Zeroable(T);
pub fn Scratch(a: lifetime).used(self: &Scratch(a)) -> usize;
```

`Scratch(a)` satisfies `Drop` (in `std/arena`, `spec/rules.md` H.3): when `Scratch(a)` is dropped at scope exit, it rewinds the parent `Arena`'s cursor and `used` counter back to the saved position in O(1) (retaining or releasing any overflow chunks allocated inside the scratch scope).

### 2.2 Example

```safec
use region = include(std/arena.sc);

fn process_batch(items: []i32) -> i32 {
    var arena = region.Arena.new(65536);
    var total: i32 = 0;

    for x in items {
        const tmp = arena.checkpoint();          // Mut loan on `arena` for this iteration
        var buf = tmp.alloc_slice(i32, 128);     // mut(b, []i32) tied to `&tmp`
        buf[0] = x * 2;
        total += buf[0];
    } // `tmp` drops here -> arena rewinds in O(1); `buf` cannot outlive this iteration!

    return total;
}
```

Nested checkpoints work naturally because `Scratch` can also offer `Scratch(a).checkpoint(b: lifetime, self: mut(b, Scratch(a))) -> Scratch(b)`.

---

## 3. Why This Is Sound With Zero New Language Rules

1. **Exclusive parent freeze (`E001`):** `arena.checkpoint()` takes `self: mut(a, Arena)`. While `tmp` is live, the parent `arena` cannot be mutated, reset, or allocated from directly — preventing interleaved long-lived allocations from being wiped out when `tmp` rewinds!
2. **No use-after-rewind (`E011` / `E017`):** Every allocation `tmp.alloc(v)` returns `mut(b, T)` tied to `ref(b, Scratch(a))`. Because `tmp` is dropped at the end of its lexical block, any attempt to return or keep `buf` past `tmp`'s drop is rejected statically by the existing borrow checker.
3. **Element safety (`E320`, `E013`):** `Scratch.alloc` and `Scratch.alloc_slice` enforce the exact same non-`Drop` (**E320**) and non-`gc` (**E013**) element restrictions as `Arena`.
4. **Interior mutability:** `Scratch(a)` is added to the closed interior-mutability list alongside `Arena` (`spec/language.md` §7.2, Q162); it is neither `Copy`, `Zeroable`, `Send`, nor `Sync`.
5. **Zero runtime overhead:** `Scratch` is a stack struct holding a pointer to `Arena` and the saved `(chunk, cursor, used)` snapshot. Rewinding is a handful of pointer/integer writes.

---

## 4. Limitation & Alternative

- **Limitation of `mut(a, Arena)` freeze:** Because `arena.checkpoint()` takes `^arena`, you cannot simultaneously hold live borrows from `arena` *before* calling `checkpoint()` and use them *after* `checkpoint()` (the `Mut` loan on `arena` would conflict with earlier `Shared` loans on `arena`, **E001**).
  - This is identical to `arena.reset()`, and is the right choice for single-arena loop scratch.
  - When a function needs to keep long-lived allocations live *while* rewinding temporary scratch (e.g., allocating a result in `out_arena` using temporary scratch), pass two arenas (`out: &Arena`, `scratch: ^Arena`) — the classic two-arena pattern, which works with zero aliasing conflicts.

---

## 5. Open Questions

1. Should `Scratch` drop **retain** overflow chunks allocated inside the scratch scope for reuse (fast steady-state loops, matches `Arena.reset`) or free them immediately? (Recommendation: retain by default, matching `Arena.reset`, with an optional `shrink_to_fit()` on `Arena`.)
2. Should `std/arena` also expose a freestanding fixed-buffer constructor `Arena.from_slice(a: lifetime, buf: slice_mut(a, u8)) -> FixedArena(a)` (referencing `OPEN-QUESTIONS.md` C22) with the same `checkpoint()` API?
