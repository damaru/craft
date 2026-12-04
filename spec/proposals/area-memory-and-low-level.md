# Proposal: Memory and Low-Level Systems

Status: **Open (needs a decision)**
Affects: `spec/language.md` §4.1, §4.7, §11.3, §12.3, §14.3, Annex B; `spec/borrow-checker.md` §10.10.

## Problem

Four low-level / memory areas remain **TBD**:
1. **Arena / region API (§11.3, §10.10):** arenas are promised, but no API (`Arena`, `alloc`, `reset`, `destroy`) or borrow-checker lifetime tie-in is specified.
2. **Reference counting (`rc` / `arc`, F5):** non-GC shared ownership for embedded/deterministic targets.
3. **Hardware & layout control:** `volatile` access form (§4.7), struct alignment/packing (`align(N)`, `packed`), bitfields, inline assembly, and SIMD.
4. **String encoding (Q14):** `str` is raw bytes; UTF-8 validation and `char` iteration are unspecified.

## Options

### A. Explicit library APIs + minimal layout pragmas/attributes
- **Arenas:** `Arena` is an `own`-like handle in `libsafec`. `a.alloc(val)` returns `mut(a, T)` tied to the arena's borrow lifetime `a`; `a.reset()` requires `^a` (so §10.4 statically rejects use-after-reset with E001, unlike Marvin's unchecked `release`).
- **Reference counting:** `Rc(T)` (single-threaded) and `Arc(T)` (with threads) as `libsafec` types using `unsafe` internally, exposing `clone()` and `&*rc` (`ref(T)` only, no `^rc` without interior-mutability cell).
- **Layout & hardware:** keep `volatile_read`/`volatile_write` builtins (§12.3); add `pragma(packed)` / `pragma(align(N))` on `struct` declarations (lowering to C11 `_Alignas` / compiler attributes); keep inline asm inside `unsafe { asm("..."); }` as a platform extension; defer SIMD to `libsafec` intrinsics.
- **Strings:** keep `str` as raw bytes (`u8` slice) and provide `std/utf8` (`is_valid_utf8`, `chars(s)` iterator) in `libsafec`.
- Pros: zero new core pointer kinds; arena safety falls out of existing `borrow-checker.md` §10.4 rules; `str` stays C-compatible.
- Cons: `Rc(T)` requires explicit `.clone()` (no implicit refcount bumps, matching design rule 2).

### B. Built-in `rc(T)` pointer kind and UTF-8-enforced `str`
- Pros: ergonomic shared ownership and guaranteed-UTF-8 strings.
- Cons: adds hidden runtime refcount increments and forces UTF-8 validation at every C FFI boundary.

## Recommendation

**Option A.** Arenas tied to `mut(a, T)` give compile-time use-after-reset safety (E001) using the borrow checker we already have; `Rc`/`Arc` and UTF-8 belong in `libsafec`.