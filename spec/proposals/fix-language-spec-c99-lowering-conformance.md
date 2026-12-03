# Proposal: Resolve C99 Lowering Conformance Gaps

Status: **Decided (6a: Choice B, 6b: Choice A, 6c: Choice A, 6d: Approved)**
Addresses: `spec/language.md` §0.3, §4.1, §4.3, §4.7, §7.1, §11.4, §12.3, §13.1; `spec/requirements.md` Design Rule 5.

## Problem

§0.3 and Design Rule 5 require every SafeC program to translate to **strictly conforming C99**, but five parts of the spec violate that guarantee:
1. **Wrapping signed arithmetic (§4.1):** Signed overflow on C99 `int32_t` is UB. Casting back from `uint32_t` to `int32_t` when out of range is implementation-defined (C99 §6.3.1.3p3).
2. **Signed arithmetic right shift (§7.1):** `>>` on negative signed integers is implementation-defined in C99 (§6.5.7p5).
3. **Zero-length arrays `[0]T` (§4.3):** Arrays lower to a C struct containing a C array, but C99 forbids both zero-length arrays (`T data[0];`) and empty structs (`struct {};`).
4. **Boehm GC (§11.4):** Conservative stack/register scanning is not strictly conforming C99.
5. **MMIO without `volatile` (§4.7, §12.3):** §12.3 claims hardware-mapped memory access works inside `unsafe`, while §4.7 leaves a dedicated `volatile` form as **TBD**. Without `volatile` in C99 output, the C compiler may elide or reorder MMIO accesses.

## Design Choices

### 1. Signed Arithmetic & Right Shift
- **Choice A: Emit unsigned arithmetic + portable C99 bit-reinterpretation helpers (`memcpy` or explicit sign-bit check)**
  - **Pros:** Strictly conforming C99 on every compliant compiler; modern C compilers optimize it to a single instruction.
  - **Cons:** Verbose generated C code.
- **Choice B: Document two's-complement target assumption in §0.3**
  Emit unsigned arithmetic with cast back to signed (or `memcpy`) and state that SafeC targets two's-complement C99 implementations (matching §4.1's IEEE-754 target requirement).
  - **Pros:** Clean generated C; honest about platform assumptions.
  - **Cons:** Relaxes "strictly conforming C99" to "conforming C99 on two's-complement targets."

### 2. Zero-Length Arrays `[0]T`
- **Choice A: Lower `[0]T` to `struct { uint8_t _dummy; }` (Recommended)**
  - **Pros:** Valid C99; preserves `[0]T` as a type without compiler extensions.
  - **Cons:** `sizeof([0]T)` is 1 in C99 rather than 0 (must be documented in §4.3 / §14.3).
- **Choice B: Disallow `[0]T`**
  - **Pros:** Avoids zero-size type layout mismatches with C.
  - **Cons:** Breaks generic/computed array lengths that instantiate with `N = 0`.

### 3. MMIO (`volatile`)
- **Choice A: Add `unsafe` volatile read/write builtins (`volatile_read(p)`, `volatile_write(p, v)`) (Recommended)**
  - **Pros:** Lowers cleanly to `*(volatile T *)p` in C99; avoids adding `volatile` as a viral type qualifier; makes §12.3 actually work.
  - **Cons:** Adds two builtins to §12.3 / §13.1.
- **Choice B: Remove MMIO from §12.3 until `volatile` is added**
  - **Pros:** No new builtins.
  - **Cons:** Violates Design Rule 4 for embedded/systems code.

### 4. Boehm GC
- Explicitly note in §0.3 and §11.4 that linking the optional Boehm GC binding in `libsafec` is target-specific and outside the strictly-conforming C99 guarantee of core SafeC.

## Proposed Resolution

1. In §0.3 and §4.1, specify that signed wrapping ops and arithmetic `>>` lower via unsigned C99 operations with defined two's-complement conversion (Choice A or B).
2. In §4.3, specify that `[0]T` lowers to `typedef struct { uint8_t _dummy; } ...;` in C99.
3. In §12.3 and §13.1, add `unsafe fn volatile_read(p: ptr(T)) -> T` and `unsafe fn volatile_write(p: ptr(T), v: T) -> void` (lowering to `volatile` pointer access in C99).
4. In §0.3 and §11.4, carve out the optional `libgc` runtime binding as platform-dependent C.