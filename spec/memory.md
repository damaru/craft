# SafeC Memory, Arenas, Reference Counting, Layout, and UTF-8

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, and `spec/concurrency.md`.

Related: `spec/language.md` (§4.1, §4.7, §11.3, §12.3, §14.3, Annex A), `spec/borrow-checker.md` (§10.10), `spec/concurrency.md` (§3).

---

## 1. Arena regions (`libsafec`, §11.3)

`Arena` is an owned bump-allocator handle in `libsafec`:

- `Arena.new(cap: u64) -> Arena` — allocates a backing buffer (or grows in chunks).
- `a.alloc(val: T) -> mut(a, T)` (receiver `self: ref(a, Arena)`) — copies/moves `val` into the arena and returns a borrow tied to `a`.
- `a.alloc_slice(T: type, n: u64) -> mut(a, []T)` — zero-initializes a slice of `n` elements tied to `a`.
- `a.reset()` (receiver `self: ^Arena`) — reclaims all arena allocations in O(1) without running element destructors (arena-allocated `T` must be `Copy` or have no `own(T)` fields).
- **Compile-time use-after-reset safety:** because `alloc` borrows `a` as `ref(a, Arena)` and `reset()` requires `^a` (`mut`), `borrow-checker.md` §10.4 statically rejects `a.reset()` while any arena-allocated borrow is still live (**E001**). Dropping `Arena` at scope exit frees the backing buffer and likewise requires no live borrows.

---

## 2. Reference counting (`Rc(T)` and `Arc(T)`)

For deterministic shared ownership without GC (`libsafec`, implemented internally with `unsafe`):

- `Rc(T)`: single-threaded reference-counted pointer (**not** `Send`, **not** `Sync`).
- `Arc(T)`: atomic reference-counted pointer (`Send` and `Sync` when `T: Send + Sync`, using `Atomic(u64)`).
- **Explicit cloning:** neither `Rc(T)` nor `Arc(T)` is `Copy` (no hidden refcount increments, design rule 2); call `r.clone()` explicitly.
- **Borrowing:** deref-borrowing yields `ref(_, T)` only (never `mut(_, T)` directly; use `Mutex(T)` or an interior-mutability cell for shared mutation). Dropping the last handle drops `T` and frees the allocation.

---

## 3. Low-level hardware and layout control

- **`volatile`:** hardware MMIO uses `volatile_read(p)` and `volatile_write(p, v)` inside `unsafe` (`spec/language.md` §12.3).
- **Layout pragmas:** `pragma(packed)` and `pragma(align(N))` (power-of-two `N`) on a `struct` declaration lower to C11 `_Alignas(N)` / compiler packing attributes. Taking a safe `&s.f` or `^s.f` to a field of a `packed` struct is an error (unaligned reference; read by copy or inside `unsafe`).
- **Inline assembly:** `unsafe { asm("..."); }` is a platform-specific extension outside core C99 lowering.
- **SIMD:** exposed via `libsafec` target intrinsics, not core syntax.

---

## 4. String encoding (`std/utf8`)

`str` remains a raw `u8` byte slice (`spec/language.md` §4.4) for zero-copy C FFI compatibility. `std/utf8` in `libsafec` provides `utf8.is_valid(s: str) -> bool`, `utf8.decode(s: str) -> (char, u64) or Utf8Err`, and `utf8.chars(s: str)` iterator.