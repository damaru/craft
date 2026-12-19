# SafeC Memory, Arenas, Reference Counting, Layout, and UTF-8

Date: 2026-12-04. Status: **normative draft**, synchronized with `spec/language.md`, `spec/borrow-checker.md`, and `spec/concurrency.md`.

Related: `spec/language.md` (§4.1, §4.7, §11.3, §12.3, §14.3, Annex A), `spec/borrow-checker.md` (§10.10), `spec/concurrency.md` (§3).

---

## 1. Arena regions (`libsafec`, §11.3)

`Arena` is an owned bump-allocator handle in `libsafec` (module `std/arena`, Tier 2, Q170):

- `Arena.new(cap: usize) -> Arena` — allocates a backing buffer (or grows in chunks).
- `ar.alloc(val: T) -> mut(a, T)` (receiver `self: ref(a, Arena)`) — copies/moves `val` into the arena and returns a borrow tied to `a`.
- `ar.alloc_slice(T: type, n: usize) -> slice_mut(a, T)` — zero-initializes a slice of `n` elements tied to `a`; requires `Zeroable(T)` (`spec/language.md` §6.1).
- `ar.reset()` (receiver `self: ^Arena`) — reclaims all arena allocations in O(1) without running element destructors, so `alloc` and `alloc_slice` reject a `T` that needs a drop (`own(T)` or a `Drop` type at any depth, `spec/language.md` §9.8) with **E320**. The check is the compiler's *needs a drop* predicate of §9.8 (Q75); no separate `NoDrop` requirement exists, and an abstract `T` in a generic counts as needing a drop unless a `where Copy(T)` bound rules it out.
- **GC-carrying elements:** the arena buffer is not traced by the collector, so `alloc` and `alloc_slice` reject a `T` that contains `gc(U)` (including `Dyn`) with **E013** (`spec/language.md` §11.4).
- **Compile-time use-after-reset safety:** because `alloc` borrows the arena variable `ar` as `ref(a, Arena)` and `reset()` requires `^ar` (`mut`), `borrow-checker.md` §10.4 statically rejects `ar.reset()` while any arena-allocated borrow is still live (**E001**). `Arena` satisfies `Drop` (`spec/language.md` §9.8): dropping it at scope exit frees the backing buffer and likewise requires no live borrows. A borrow used after the arena is destroyed is **E011** (`spec/language.md` §11.3); E017 is the separate family "stored a borrow it may not keep" (Q162). `Arena` is interior-mutable (`ref(a, Arena)` allocation writes the arena's cursor, `spec/language.md` §7.2).

---

## 2. Reference counting (`Rc(T)` and `Arc(T)`)

For deterministic shared ownership without GC (`libsafec`, implemented internally with `unsafe`):

- `Rc(T)`: single-threaded reference-counted pointer (**not** `Send`, **not** `Sync`).
- `Arc(T)`: atomic reference-counted pointer (`Send` and `Sync` when `T: Send + Sync`, using `Atomic(usize)` counts from `std/atomic`).
- Both live in the Tier 2 module `std/rc` (Q170). The heap block carries a strong and a weak count (all strong handles together hold one implicit weak): `T` is dropped when the strong count reaches 0 and the block is freed when the weak count reaches 0. `Weak(T)` and `ArcWeak(T)` (Q180) are the non-owning handles on that layout: `Rc.downgrade`/`Arc.downgrade` make one, `upgrade` returns `Option(Rc(T))` / `Option(Arc(T))` and is `None` once `T` is dropped (`ArcWeak.upgrade` raises the strong count only while it is non-zero, by a CAS loop); `Weak` is neither `Send` nor `Sync`, `ArcWeak(T)` is exactly when `Arc(T)` is; neither is `Copy` and both satisfy `Drop`.
- **Explicit cloning:** neither `Rc(T)` nor `Arc(T)` is `Copy` (no hidden refcount increments, design rule 2); call `r.clone()` explicitly.
- **Borrowing:** the only access to the shared value is a shared borrow tied to the handle it is reached through:
  ```
  pub fn Rc(T: type).get(a: lifetime, self: ref(a, Rc(T))) -> ref(a, T);
  pub fn Arc(T: type).get(a: lifetime, self: ref(a, Arc(T))) -> ref(a, T);
  ```
  Deref-borrowing `&r` and field access through `r` are sugar for `r.get()` and carry the same lifetime, so the borrow cannot outlive the handle it came from and the handle cannot be dropped, moved or reassigned while the borrow is live (`borrow-checker.md` §10.4). There is no `mut(_, T)` access; shared mutation goes through `Mutex(T)` or an interior-mutability cell. `Rc(T)` and `Arc(T)` may also satisfy `Deref(Rc(T), T)` (never `DerefMut`) next to `get` (`spec/language.md` §7.2, Q155), a library choice; a type that satisfies `Deref` may not declare `self` methods (E321), so a handle that does has `get`, `clone` and the other operations as qualified associated functions (`Rc.clone(&r)`). All four handle types (`Rc`, `Arc`, `Weak`, `ArcWeak`) are interior-mutable (the counts are written through `self: ref`), so `strong_count()` and `upgrade` are impure in `requires`/`ensures` and a handle's place is never a C `const`-defined object (Q162); the count lives in the heap box and there are no constant constructors. Both types satisfy `Drop` (`spec/language.md` §9.8): dropping a handle decrements the count, and dropping the last handle drops `T` and frees the allocation.
- **GC-carrying payloads:** `Rc(T)` and `Arc(T)` of a GC-carrying `T` allocate from the GC binding's traced storage (`spec/language.md` §11.4).

---

## 2a. Containers: `Vec(T)` and `Map(K, V)` storage and drops

`Vec(T)` (`std/vec`) and `Map(K, V)` (`std/map`) are library types built with `unsafe` (`spec/language.md` §4.5, `spec/modules-and-tooling.md` §2). The language fixes these properties of them:

- **Storage.** The element buffer comes from explicit allocation (`spec/language.md` §11.2). When the element type (`T`, or `K` or `V`) is GC-carrying, the buffer is allocated and released through the GC binding's traced storage instead (`spec/language.md` §11.4), so `gc` handles held in a container stay visible to the collector. The choice is made per instantiation; there is no separate `GcVec` type.
- **Drops (Q137).** `Vec(T)` and `Map(K, V)` satisfy `Drop` for every element type; each is an owner (not `Copy`, not `Zeroable`) because it owns its buffer. The element loop runs only when the element type needs a drop; `drop(x)` on a value that needs no drop is a no-op move (`spec/language.md` §13.1), so one generic `satisfy Drop(Vec(T))` suffices and the compiler elides the loop. Dropping a `Vec(T)` drops its live elements in reverse index order (the order a fixed array uses, `borrow-checker.md` §10.3) and then frees the buffer. Dropping a `Map(K, V)` drops each live key and value exactly once, each entry's value before its key, in an unspecified entry order, and then frees the table. When the element type is GC-carrying, the buffer is released through the binding's traced release (`GC_FREE`, `spec/language.md` §11.4). Elements removed with `pop`, `remove` or `take`-style operations are moved out to the caller and not dropped again.
- **Growth.** Growth and rehashing move elements bitwise without dropping them; an element borrow held across growth is E015, the growth-specific form of E001 (`spec/language.md` §11.6).

---

## 2b. Interior-mutability cells (`std/cell`)

A shared borrow never permits a write (`borrow-checker.md` §10.4). Data that is reachable only through shared access, the target of a `gc(T)` handle (`spec/language.md` §11.4), the payload of an `Rc(T)`, and the internals of `Dyn` (`spec/dyn.md` §2.2), is mutated through a cell. `std/cell` provides two single-threaded cells; `Mutex(T)`, `RwLock(T)` (`std/sync`) and `Atomic(T)` (`std/atomic`) (`spec/concurrency.md` §5) are the thread-safe ones. Both cells are library types built with `unsafe`, and the language fixes these properties of them.

- **`Cell(T)`**, for `T` satisfying `Copy`. It hands out values, never borrows of its contents, so no borrow into it can be invalidated:
  ```
  pub fn Cell(T: type).new(v: T) -> Cell(T) where Copy(T);
  pub fn Cell(T: type).get(self: ref(Cell(T))) -> T;
  pub fn Cell(T: type).set(self: ref(Cell(T)), v: T);
  pub fn Cell(T: type).replace(self: ref(Cell(T)), v: T) -> T;
  ```
  A `Cell(T)` of a non-`Copy` `T` is error E505 (no satisfaction of `Copy(T)`). `Cell(T)` lowers to `T` (same size and alignment).
- **`RefCell(T)`**, for any `T`, with a run-time borrow state (unborrowed, `n` shared borrows, or one exclusive borrow):
  ```
  pub fn RefCell(T: type).new(v: T) -> RefCell(T);
  pub fn RefCell(T: type).borrow(a: lifetime, self: ref(a, RefCell(T))) -> Ref(a, T);
  pub fn RefCell(T: type).borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> RefMut(a, T);
  pub fn RefCell(T: type).try_borrow(a: lifetime, self: ref(a, RefCell(T))) -> Result(Ref(a, T), BorrowErr);
  pub fn RefCell(T: type).try_borrow_mut(a: lifetime, self: ref(a, RefCell(T))) -> Result(RefMut(a, T), BorrowErr);
  pub fn RefCell(T: type).into_inner(self: RefCell(T)) -> T;
  ```
  `borrow` succeeds unless an exclusive borrow is live; `borrow_mut` succeeds only when no borrow is live. A conflicting `borrow` or `borrow_mut` traps (`spec/language.md` §14.4) with a message naming the cell's type and the conflicting borrow; `try_borrow` and `try_borrow_mut` return `Err(BorrowErr)` instead, where `BorrowErr` is the plain enum `{ SharedLive, ExclusiveLive }` naming the borrow that blocked the request; it satisfies `Error` (`spec/errors.md` §3). The guards `Ref(a, T)` and `RefMut(a, T)` deref-borrow to `ref(_, T)` and `mut(_, T)` respectively, with the lifetime of the guard; they satisfy `Drop`, and dropping a guard restores the borrow state. A guard's lifetime `a` is tied to the shared borrow of the cell, so the cell cannot be moved or dropped while a guard is live (`borrow-checker.md` §10.4). There is no operation that ends a guard without dropping it.
- **Properties of both cells.**
  - Neither is `Copy`; both are owners exactly when `T` is, and need a drop exactly when `T` does (`spec/language.md` §9.8). `Cell(T)` and `RefCell(T)` are `Zeroable` when `T` is (Q162); the all-zero `RefCell` state is unborrowed. `Cell(T)` requires `where Copy(T)` (Q156).
  - Both are invariant in `T` (`borrow-checker.md` §10.6).
  - `Send` when `T` is `Send`; never `Sync`. `Ref` and `RefMut` are neither `Send` nor `Sync` (`spec/concurrency.md` §3).
  - A place of a cell type is interior-mutable (the closed list of `spec/language.md` §7.2, Q155, Q162): it may not be read in a `requires`/`ensures` expression (E513, `spec/rules.md` B.4), in a C.3a fact term, or in a proof (E503, `spec/rules.md` C.5), and it is never emitted as a C `const`-defined object.
  - **Guards (Q155).** `Ref(a, T)` and `RefMut(a, T)` satisfy `Deref` (`RefMut` also `DerefMut`), so `&g` is `ref(_, T)` and `^g` is `mut(_, T)` (`var` binding) as in `spec/language.md` §7.2; the guard cannot be moved, dropped or reassigned while a derived borrow lives. No user expression has type `ref(_, Ref(a, T))`: guard operations are consuming associated functions (`Ref.map(g, f)`, `MutexGuard.unlock(g)`) or live on the cell, and a guard declares no `self` methods (E321).
  - A cell holding a GC-carrying `T` is GC-carrying; a cell may be the target of a `gc` handle, as in `gc(RefCell(Node))`, which is the checked way to mutate GC-managed data in safe code.
- **`Dyn`.** `DynList` and `DynMap` keep their contents in a `RefCell`; `Dyn` operations hold a guard only for the duration of one operation, so they never return a borrow into the container (`spec/dyn.md` §2.2).

---

## 3. Low-level hardware and layout control

- **`volatile`:** hardware MMIO uses `volatile_read(p)` and `volatile_write(p, v)` inside `unsafe` (`spec/language.md` §12.3).
- **Layout pragmas:** `pragma(align(N))` (power-of-two `N`) and `pragma(packed)` are written immediately before a `struct` declaration and apply to that declaration only as item pragmas (`spec/language.md` §3.1, Q111). Their lowering is split by what C99 can express (`spec/language.md` §0.3, Q63):
  - **`align(N)` up to the maximum standard alignment** is core C99. Let `A` be the largest alignment of the C99 standard object types (`long double`, `uint64_t`, `double`, `void *`, function pointers) on the target. When `N <= A`, the struct lowers to a C `struct` whose first member is a `union` of the struct's fields and a standard type of alignment at least `N`, so the struct's alignment is at least `N` with no extension. Member names are not part of the language. A requested `N` at or below the struct's natural alignment has no effect and is reported as a warning.
  - **`align(N)` with `N > A` (over-alignment)** cannot be expressed in C99. It lowers through the platform layer: C11 `_Alignas(N)` or a compiler attribute, chosen by the target description. A program that uses it is outside design rule 5 for that declaration, and the build report lists each such declaration. `box` of an over-aligned type uses an aligned allocation from the same platform layer (C99 `calloc` only guarantees `A`).
  - **`pragma(packed)`** cannot be expressed in C99. It lowers to the target's packing attribute or pragma, is outside design rule 5 for that declaration, and is listed in the build report. A target with no packing mechanism rejects it with an error. Taking a safe `&s.f` or `^s.f` to a field of a `packed` struct is an error (unaligned reference; read by copy or inside `unsafe`). A `packed` struct is not C-ABI-compatible by value (`spec/language.md` §13.3) unless the foreign declaration states the same packing.
- **Inline assembly:** `unsafe { asm("..."); }` is a platform-specific extension outside core C99 lowering. It lowers to the target compiler's `asm` form, is listed in the build report, and is rejected by a target without one (`spec/language.md` §0.3, Q63).
- **SIMD:** the builtin vector types `vec(T, N)` and `mask(N)` (`spec/language.md` §4.2, Q202), lowered to C99 structs with loops by default or to the `vector_size` extension where the target selects it. Per-ISA intrinsics are `unsafe` intrinsic declarations in the compiler units `std/simd/x86` and `std/simd/arm`. `pragma(target_features(...))` marks a function that may use ISA features; calling it is `unsafe` unless the target guarantees them.
- **Item attributes (Q204).** Reserved attribute pragmas (`inline`, `noinline`, `cold`, `hot`, `section`, `naked`, `interrupt`, `weak`, `used`) are not available yet; when specified, an attribute that cannot be lowered is E410 unless it is a hint, each target-extension attribute is listed in the build report, and no attribute changes the meaning of safe code.
- **`restrict` contract (Q201).** When `--restrict` is enabled (the default), the C output emits C99 `restrict` on: `mut(a, T)` and `slice_mut(a, T)` parameters (lowered as `T * restrict`); and `ref(a, T)`, `[]T`, and `str(a)` parameters whose pointee type `T` is a **freeze type** (contains no interior-mutable type from §2b; lowered as `const T * restrict` or hoisted `const T * restrict` in the prologue). Under C99 §6.7.3.1p4, the resulting obligations are: (1) for `mut` / `slice_mut`, the pointed-to bytes must not be read or written during the call through any pointer not derived from that parameter — constructing aliasing `mut` borrows (or a `mut` aliasing a `ref`) in `unsafe` code is undefined behaviour; (2) for freeze-type `ref` / `[]T` / `str(a)`, aliasing with other `ref` / `[]T` / `str(a)` parameters is **defined and valid** (including in `unsafe` code), but modifying any pointed-to byte during the call through any path (raw `ptr`, `var` global, FFI, or another thread) is undefined behaviour; (3) for non-freeze `ref`, neither `const` nor `restrict` is emitted on the pointee.
- **Range-disjointness contract (Q205).** `unsafe` library code may build several exclusive views over one buffer (`split_at_mut`, `chunks_mut`, tensor views split along an axis) only when the sets of elements each view can reach are pairwise disjoint for the views' lifetimes. Views that interleave are allowed when their element sets are disjoint; `restrict` concerns the elements accessed, not address ranges. A view type that holds the right to its elements without a borrow field records it with `Held(a, T)` (`spec/generics.md` §2).

---

## 4. String encoding (`std/utf8`)

`str(a)` remains a raw `u8` byte view with a lifetime (`spec/language.md` §4.4, Q56) for zero-copy C FFI compatibility. `std/utf8` in `libsafec` provides `utf8.validate(a: lifetime, b: slice(a, u8)) -> str(a) or Utf8Err` (the checked way to make a non-literal `str`); the unchecked view is `str.from_bytes(a: lifetime, b: slice(a, u8)) -> str(a)` (no UTF-8 check; safe, because §4.4 does not require UTF-8; B18, `spec/lib/utf8.md`), `utf8.is_valid(s: str) -> bool`, `utf8.decode(s: str) -> (char, usize) or Utf8Err`, `utf8.encode(c: char) -> ([4]u8, usize)` (the UTF-8 bytes of `c` and their count, Q162), and `utf8.chars(a: lifetime, s: str(a)) -> Utf8Chars(a)`, an iterator that satisfies `Iterator(Utf8Chars(a), char)` (language §8.5, Q85) and yields one U+FFFD per maximal ill-formed subsequence (Unicode §3.9, substitution of maximal subparts), so `for c in utf8.chars(s) { ... }` iterates code points. The error type is `Utf8Err { at: usize, kind: Utf8ErrKind }`, where `at` is the byte offset of the first byte of the ill-formed sequence (Q162).

---

## 4a. Owned strings and C strings (`std/str`)

`str(a)` only borrows. Text built at run time lives in an owned buffer, and conversion to and from C's NUL-terminated `char *` goes through the explicit types of this section (Q129). All of them are library types in `std/str`, built with `unsafe` on top of `Vec(u8)` (§2a).

**`String`: owned bytes.** `String` owns a growable byte buffer from explicit allocation (`spec/language.md` §11.2). Like `str`, it does not require its bytes to be UTF-8; `std/utf8` checks and decodes.

```
pub fn String.new() -> String;
pub fn String.from_str(s: str) -> String;                         // copies the bytes
pub fn String.from_bytes(b: []u8) -> String;                      // copies the bytes
pub fn String.as_str(a: lifetime, self: ref(a, String)) -> str(a);
pub fn String.as_bytes(a: lifetime, self: ref(a, String)) -> slice(a, u8);
pub fn String.len(self: &String) -> usize;
pub fn String.push_str(self: ^String, s: str);
pub fn String.push_byte(self: ^String, b: u8);
pub fn String.clear(self: ^String);
pub fn String.to_cstring(self: &String) -> CString or NulErr;     // copies, appends NUL
```

- `String` is an owner: it is not `Copy` (copy with `String.from_str(s.as_str())`), it satisfies `Drop` (dropping frees the buffer), and it is `Send` and `Sync` as `Vec(u8)` is (`spec/concurrency.md` §3). It is not GC-carrying.
- A `str(a)` from `as_str` is a shared borrow of the `String` (`borrow-checker.md` §10.4): `push_str`, `push_byte` and `clear` need `^s` and are E001 while it is live, so growth can never leave a dangling `str`.
- `String` satisfies `IndexRef(String, usize, u8)` and `Index(String, usize, u8)` (so `s[i]` is a `u8` in value and place context), and `IntoIter` over its bytes as `[]u8` does (`spec/language.md` §7.1, §8.5). `AsStr` governs only range indexing (`s[lo..hi]` is a `str`). There is no `IndexMut` or `IndexSet` on `String` in v1; mutation of bytes goes through an explicit method (Q162).

**`CString`: owned NUL-terminated bytes for C.** A `CString` owns a buffer of bytes with no interior NUL followed by exactly one NUL.

```
pub fn CString.from_str(s: str) -> CString or NulErr;            // copies; NulErr if s contains a 0 byte
pub fn CString.from_bytes(b: []u8) -> CString or NulErr;
pub fn CString.as_ptr(a: lifetime, self: ref(a, CString)) -> ptr const c_char;
pub fn CString.as_str(a: lifetime, self: ref(a, CString)) -> Result(str(a), Utf8Err);   // without the NUL; fallible, not AsStr (language Q139)
pub fn CString.into_string(self: CString) -> String;             // drops the NUL
```

- `as_ptr` is safe to call; the pointer is valid while the borrow `a` is live, and the borrow checker keeps the `CString` alive and unmodified for that span (the result carries the loan of `self`, `borrow-checker.md` §10.6). Passing the pointer to a foreign call is the usual `unsafe` call (§13.3); using it after `a` ends is undefined, as for any raw pointer.
- `CString` is an owner, satisfies `Drop`, and is `Send` and `Sync`.
- A compile-time string may be converted without allocation: `str.cstr("...")` (the compile-time function `cstr` of `std/str`, called through the import alias, Q161) takes any compile-time `str` (a literal, a raw string, or a `const` of type `str(static)`), emits its own static array with exactly one trailing NUL and yields a `CStr(static)` (`spec/language.md` §4.4). An interior NUL is rejected at compile time with E601 naming the byte offset. `CStr.from_lit` no longer exists.

**`CStr(a)`: borrowed C string.** `CStr(a)` is a borrowed, NUL-terminated byte view with lifetime `a`, laid out as a pointer and a length (excluding the NUL). It is `Copy`.

```
pub unsafe fn CStr.from_ptr(a: lifetime, p: ptr const c_char) -> CStr(a);   // scans for the NUL
pub fn CStr(a: lifetime).as_ptr(self: ref(CStr(a))) -> ptr const c_char;
pub fn CStr(a: lifetime).as_str(self: CStr(a)) -> Result(str(a), Utf8Err);   // fallible, not AsStr (language Q139)
pub fn CStr(a: lifetime).to_string(self: CStr(a)) -> String;
```

- `CStr.from_ptr` is `unsafe`: the caller asserts that `p` points at a NUL-terminated buffer that stays valid and unmodified for `a` (a conversion from a raw pointer to a borrow, `spec/language.md` §12.3). This is the way C strings from foreign code (`argv` elements, `getenv`, ...) become `str(a)`.
- `NulErr` records the index of the first interior NUL byte; it is a plain struct `{ pos: usize }` and satisfies `Error` (`spec/errors.md` §3).