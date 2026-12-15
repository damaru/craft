# Proposal: Require Explicit Dereference for Raw Pointers

Status: **Adopted (ISS-216, Annex Q206)** — the normative text is in `spec/language.md` §7.1, §7.2, §7.3 and §12.3; this file is kept as the design record.
Amends: `spec/language.md` §7.1, §7.2, §7.3, §12.3, §15.2 (diagnostic notes), Annex Q23; `spec/requirements.md` FR-11.5, FR-11.7, FR-24.4, AC-11.x; `spec/rules.md` I21; `spec/borrow-checker.md` §10.4 (editorial cross-reference only).

`spec/grammar.md` is **not** amended: `(*p).f` and `p[i]` already parse with the existing postfix and prefix grammar. No new keyword, token or diagnostic code is added.

## Problem

Raw-pointer field access is currently hidden behind the same `.` token as safe borrow access:

- `spec/language.md` §7.2 states that field access through a pointer is automatic and that "The same applies to `ptr(T)` only inside `unsafe`". So inside an `unsafe` block, `p.x` silently means `(*p).x`.
- `spec/requirements.md` FR-11.7 and FR-24.4 and `spec/rules.md` I21 repeat the rule; Annex Q23 lists "auto-deref through borrows and pointers" as one decision.
- In `compiler/src/sema/autoderef.c`, `builtin_step()` strips `TY_PTR` in the same switch arm as `TY_REF`, `TY_MUT`, `TY_OWN` and `TY_GC`, so field access, method lookup and indexing all look through a raw pointer.

That makes a raw dereference lexically invisible inside an `unsafe` block: `m.x = 1;` on an exclusive borrow and `p.x = 1;` on a raw pointer look identical, even though only the second one relies on an unchecked, potentially null pointer. The `unsafe` block marks the region, not the operation, and blocks can be large.

There is also an inconsistency: §7.1 defines `x[k]` through the `Index`/`IndexRef`/`IndexMut`/`IndexSet` requirements, and the prelude does **not** give `ptr(T)` any of those satisfactions. Today `p[i]` on a raw pointer is rejected with E505:

```
error: E505: type 'ptr(i32)' does not satisfy 'Index' for key type '?6'
```

So the §7.2 sentence promising indexing auto-deref through `ptr(T)` describes a rule that the requirement table cannot express and the compiler does not implement.

## Goals

1. Make every raw-pointer dereference lexically explicit, so it stands out from safe borrow and owned-pointer access.
2. Keep a convenient, C-familiar indexed form `p[i]` for raw pointer arithmetic, defined as an `unsafe` operation and as sugar for `*(p + i)`.
3. Leave safe handles (`ref`, `mut`, `own`, `gc`, user `Deref`) and their ergonomics unchanged.

## Non-goals

- No change to `*p`, to pointer arithmetic `p + i` / `p - i`, or to casts (`&x as ptr T`, `ptr T as ptr const T`, etc.).
- No change to `unsafe` blocks or `unsafe fn`; a raw dereference still needs an `unsafe {}` block, including inside an `unsafe fn` (§12.2).
- No `->` operator (rejected in previous discussion) and no Zig-style postfix `p.*` (would require grammar work and a second dereference spelling).

## Design choices

### Choice A: Strict explicit `*` everywhere (Rust-style, no raw `p[i]`)

Raw pointers support only `*p`; field access is `(*p).f`, method calls are `(*p).m()`, and indexing is written `*(p + i)`. This matches Rust's rule for `*const T` / `*mut T`.

- **Pros:** One rule, no built-in indexing special case; the strongest lexical signal; the existing E505 for `p[i]` stays.
- **Cons:** Pointer loops become noisy (`*(p + i)`), and indexed access is the most common raw-pointer operation after whole-value dereference.

### Choice B: Explicit `*` for projection, keep `p[i]` as `unsafe`-only sugar (recommended)

Field access and method calls through a raw pointer must use explicit dereference: `(*p).f`, `(*p).m()`. Indexing `p[i]` remains available as a built-in raw-pointer rule, allowed only inside `unsafe`, with the meaning `*(p + i)`.

Rationale for treating `[i]` differently from `.`:

- `p[i]` is a compound operation: an offset and a dereference in one construct. It has no non-dereferencing reading on a pointer, so there is nothing for it to be confused with.
- `.` is a pure projection that is also the safe spelling on values, `ref`, `mut`, `own` and `gc`. Removing implicit dereference from `.` is what makes `p.x` vs `m.x` distinguishable; `[i]` already denotes an access into an object, and its safety is fixed by the base type (`array`/`slice` bounds-checked, `ptr` unchecked).
- The ergonomic loss of banning `p[i]` is larger than the clarity gain: `*(p + i)` is noticeably longer than `p[i]` and `p[i]` is C's conventional spelling.

- **Pros:** Raw field access stands out; indexed loops stay readable; matches the user-facing rule "raw pointers never implicit-deref for projection, but `[]` is raw pointer indexing".
- **Cons:** Two rules instead of one; `p[i]` and `p[i] = e` require a built-in compiler rule because raw pointers do not satisfy `Index*`.

### Choice C: Keep the status quo

- **Pros:** No change, no migration.
- **Cons:** The core problem remains: raw field access is indistinguishable from safe access, and spec/compiler disagree about raw indexing.

### Why not implement `p[i]` through `Index` satisfactions for `ptr(T)`?

Satisfying `Index(T, K, V)` for a raw pointer would let safe generic code call `get(&p, i)` and would make the operation look like an ordinary requirement call. It cannot encode the `unsafe` precondition in the requirement signature, and `IndexRef`/`IndexMut` would produce borrows out of raw memory without an `unsafe` gate at the operation. A built-in rule in the index resolver, like built-in array/slice indexing, is the right place: it can check the `unsafe` context, enforce `ptr const T` read-only, and lower directly to `p[i]`/`*(p + i)`.

## Proposed resolution (Choice B)

### 1. `spec/language.md` §7.2 (Borrows and dereference)

Replace the two bullets that apply auto-dereference to raw pointers:

- Change "Field access through a pointer or borrow is automatic ... A raw `ptr(T)` is covered by the `unsafe` rule below." to state that field access and indexing are automatic through a **borrow or `own`/`gc` pointer**, and that a raw `ptr(T)` does **not** auto-dereference.
- Change "The same applies to `ptr(T)` only inside `unsafe`." to: "A raw `ptr(T)` is never auto-dereferenced, inside or outside `unsafe`: field access and method calls require an explicit `*` (`(*p).f`, `(*p).m()`), and whole-value access is `*p`."
- Add a bullet **Raw pointer field access and methods**: `p.f` and `p.m()` on `p: ptr(T)` are an error; write `(*p).f` and `(*p).m()`. Inside `unsafe`, `*p` is a place of type `T` and ordinary field/method syntax applies to that place. The explicit dereference is the unsafe operation; `(*p).f` outside `unsafe` is E400.
- Add a bullet **Raw pointer indexing**: for `p: ptr(T)`, `p[i]` is a built-in indexing form, not an `Index`/`IndexSet` satisfaction. It requires `unsafe` (E400 outside an `unsafe` block). Inside `unsafe`, `p[i]` is exactly `*(p + i)`:
  - it is a place of type `T`, so reading, writing, `p[i] = e`, `p[i] op= e`, `&p[i]` and `^p[i]` follow the ordinary place rules;
  - `p: ptr const T` yields a read-only place; writing is E003 even inside `unsafe`;
  - the key is any integer type, as for arrays and slices (§7.1); no bounds check is performed, and `p` being `null` or the result lying outside its object is undefined behaviour (as for `*p` and pointer arithmetic, §7.3);
  - `p[i].f` is ordinary field access on the `T` place produced by `p[i]`; it is not an implicit dereference of `p`;
  - the rule applies only inside an `unsafe {}` block, not merely inside an `unsafe fn` body (§12.2).
- The `Deref`/`DerefMut` resolution paragraph (§7.2) is unchanged for user smart pointers, but the built-in chain no longer includes `TY_PTR`: the resolution order for method, field and index lookup is own type first, then `ref`/`mut`/`own`/`gc` deref steps and at most one user `Deref` step, never an automatic step through `ptr(T)`.

### 2. `spec/language.md` §7.1 (Operators, indexing)

In the indexing bullets, add explicitly:

- For a base expression of type `ptr(T)`, `x[k]` is resolved by the built-in raw-pointer rule of §7.2, before any `Index*` requirement lookup; `ptr(T)` has no prelude `Index*` satisfaction and user code may not add one (the same way `ptr(T)` has no user-satisfiable role for array/slice indexing).
- The value/shared-place/exclusive-place context rules apply to `p[i]` as to array indexing: value context reads `T`, shared-place yields a shared borrow of the element place, exclusive-place yields an exclusive borrow; the write forms lower to the same place write as `*(p + i) = e`. A missing `unsafe` context is E400, not E505.

### 3. `spec/language.md` §7.3 (Pointer arithmetic)

Add: "`p[i]` on a raw pointer is the indexed form of pointer arithmetic and is equivalent to `*(p + i)`; it is allowed only inside `unsafe` (§7.2). There is no bounds check. Pointer arithmetic, including `p[i]`, requires a pointee type of known size; `ptr(void)` and pointers to function types are rejected (E300)."

### 4. `spec/language.md` §12.3 (Operations allowed in `unsafe`)

Add "indexing a raw pointer (`p[i]`, equivalent to `*(p + i)`)" to the list of unsafe operations, next to "Dereferencing raw pointers, including writes through them".

### 5. `spec/requirements.md`

- **FR-11.5**: "Pointer arithmetic is allowed only on raw pointers `ptr(T)` and only inside `unsafe` (including `p[i]`, which denotes `*(p + i)`). Borrows have no pointer arithmetic ..."
- **FR-11.7**: "Field access and indexing auto-dereference through `own`, `ref` and `mut`. A raw `ptr(T)` never auto-dereferences: field access and method calls require an explicit `(*p)`; raw indexing `p[i]` is allowed only inside `unsafe` and denotes `*(p + i)` (FR-11.5)."
- **FR-24.4**: mirror FR-11.7.
- Add acceptance criteria:
  - **AC-11.x**: `p.f` and `p.m()` on `p: ptr(T)` are rejected, inside and outside `unsafe`; `(*p).f` and `(*p).m()` are accepted inside `unsafe` and rejected outside with E400.
  - **AC-11.y**: `p[i]` and `p[i] = e` on `ptr(T)` are accepted inside `unsafe` and rejected outside with E400; `p[i]` on `ptr const T` rejects a write with E003; `p[i]` on `ptr(void)` or a function-pointer type is rejected with E300.
  - **AC-11.z**: `p.x` error diagnostic names the explicit fix `(*p).x` (or `p[0].x`); it must not merely report a missing field on the pointer type.

### 6. `spec/rules.md` I21 and Annex Q23

- **rules.md I21**: "§7.2: auto-dereference names borrows and `own` (not raw `ptr`); raw pointer projection requires explicit `*`, raw `p[i]` requires `unsafe`."
- **language.md Annex Q23**: replace "auto-deref through borrows and pointers" with "auto-deref through borrows, `own` and `gc`; explicit `*` for raw pointer projection; `unsafe` raw indexing `p[i]` = `*(p + i)`". On adoption, record the change as a new Annex A decision row (or amend Q23 in place, per the proposal's disposition at adoption).

### 7. Diagnostics (§15.2)

No new error codes. Reuse:

- **E400** — `p[i]` on a raw pointer outside an `unsafe` block; `(*p).f` outside `unsafe`.
- **E200** — field or method access on a raw pointer (`p.f`, `p.m()`), with a targeted message and help: "cannot access field `f` through raw pointer `ptr(T)`; dereference explicitly with `(*p).f`".
- **E003** — write to `p[i]` or `(*p).f` when `p: ptr const T`.
- **E300** — `p[i]` or `p + i` on `ptr(void)` or a pointer to a function type.

## Compiler impact

- `compiler/src/sema/autoderef.c`: remove `TY_PTR` from `builtin_step()` so field access, method lookup and indexing no longer look through raw pointers. Keep `TY_PTR` handling in `tc_place_mutable()` for the explicit `(*p)` place; a `ptr const T` element stays read-only.
- `compiler/src/sema/index.c` and `index_set.c`: add a `TY_PTR` base case before the requirement lookup (mirroring built-in array/slice indexing) that:
  - requires `unsafe` context,
  - constructs the equivalent of `*(p + i)` with the same key typing as array indexing (any integer type, `int_like`),
  - marks `ptr const T` read-only (E003 on write),
  - supports value, shared-place and exclusive-place contexts and the assignment/compound-assignment rewrites,
  - rejects `ptr(void)` and function-pointer pointees (E300).
- `compiler/src/sema/method.c`: the auto-deref chain must not step through `TY_PTR`; a method call on a raw pointer reports E200 with the `(*p).m()` suggestion (not an ordinary "no method" message that omits the fix).
- Tests:
  - Update `compiler/tests/native/ok_member_array_index.sh`, which currently uses `unsafe { p.a[3] }` on `p: ptr S`; change it to `(*p).a[3]` (or `p[0].a[3]` to exercise the new indexing).
  - Add tests for raw field/method rejection in and out of `unsafe`, explicit `(*p).f` acceptance, `p[i]` read/write inside `unsafe`, `p[i]` outside `unsafe` (E400), `ptr const T` write (E003), `ptr(void)` arithmetic/indexing (E300), and `p[i].f`.
  - No `spec/examples/*.sc` use raw-pointer field access today; verify with a compile of the examples when applying.

## Edge cases to confirm during implementation

1. **Index type.** "Any integer type" matches array/slice indexing in §7.1 and `index.c`'s `int_like`; negative values and usize conversion follow C pointer arithmetic (`isize`-like offset) or are UB out of range.
2. **`ptr(void)` and function pointers.** §7.3 currently does not say they cannot be arithmetic operands. This proposal makes both pointer arithmetic and `p[i]` on them E300, matching C99's requirement for a complete object type.
3. **`&p[i]` / `^p[i]`.** They form a borrow from raw memory. This is already inside `unsafe`; the programmer asserts validity and lifetime, as with `&*p`. `^p[i]` on `ptr const T` is E003.
4. **Const pointee reads.** `(*p).f` and `p[i]` on `ptr const T` read as `T`; earlier compiler testing showed auto-deref field read through `ptr const T` was not accepted (`cptr.x` gave E200) and required `(*cptr).x`. Removing raw auto-deref makes the explicit form the only spelling, which removes that inconsistency.
5. **Lowering.** `(*p).f` and `p[i].f` lower to C `p->f` / `p[i].f`; `p[i]` lowers to C `p[i]` (or `*(p + i)`), with the existing pointer-arithmetic scaling of §7.3 and `emit_index_expr.c`/`emit_expr.c`.

## Migration

- Existing code that writes `p.f` or `p.m()` on a raw pointer must add `(*p)`.
- `p[i]` on a raw pointer is rejected today (E505), so enabling the built-in rule is additive for users; only internal tests expecting E505 on `ptr` indexing need updating.
- Safe code using `.` on `ref`, `mut`, `own`, `gc` and `Deref` types is unchanged.

## Compatibility with the rest of the spec

- §4.2/§4.8: unchanged; `ptr` remains `Copy`, `Zeroable` and `null`-able, and the `as` conversions are unchanged.
- §12.2: unchanged; an `unsafe fn` body is still checked and an `unsafe {}` block is still required around the operation.
- §13.1 `raw_ptr(s)`: unchanged; obtaining the pointer is safe, using `p[i]` or `(*p).f` requires `unsafe`.
- `spec/errors.md`, `spec/lib/*.md`: no changes required; library code must use the explicit forms inside its `unsafe` blocks.
