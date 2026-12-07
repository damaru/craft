# Proposal: SIMD Vector Types (`vec(T, N)`) and Target Features

Status: **Adopted and applied (Q202), 2026-12-07**
Affects: `spec/language.md` §4.2 (builtin type constructors), §0.3 and Q63 (target extensions), §13.3 (`cinclude`), `spec/memory.md` §3 ("SIMD: exposed via libsafec target intrinsics, not core syntax"), `spec/lib/target.md`.
Why now: a vector type touches the type system, layout, the C ABI rules, `cinclude`, and the prelude name space. Each of those is expensive to extend after release.

## Problem

`spec/memory.md` §3 says SIMD is exposed through libsafec intrinsics. That cannot work as stated:

1. `cinclude "immintrin.h"` does not translate. `__m128`/`__m256` are compiler vector-extension types with no C99 form, and the intrinsics are `static inline` functions with target attributes (Q67 translates only declarations that map to C99).
2. A libsafec wrapper such as `sc_f32x4_add(a, b)` is an out-of-line call per operation. That removes the benefit unless the C compiler inlines across the library boundary, which it cannot do for a prebuilt archive (`bindings.md` §1.6: one function per object file).
3. Any later built-in vector type must pick a layout and ABI. If users have already written their own `struct F32x4 { l: [4]f32 }` and passed it to C, a new built-in cannot reuse that name or its representation.

## Design choices

### Choice A: intrinsics only (status quo in memory.md)
Not viable for the reasons above. Left as the escape hatch (Choice C).

### Choice B: portable `vec(T, N)` with a C99 fallback (recommended core)
- Builtin type constructor `vec(T, N)` for `T` in `i8..i64`, `u8..u64`, `f32`, `f64` and `N` a power of two (1 to 64 lanes). It is `Copy`, has no drop, and `sizeof(vec(f32, 8)) == 32`, `alignof` is `sizeof` (capped by the target).
- Lowering, selected by the target description (like `packed`, Q63):
  - **Portable (default):** `struct { T lane[N]; }`, element-wise loops. Strict C99, rule 5 holds, and the C compiler's auto-vectoriser usually turns the loops into SIMD.
  - **Extension (opt-in per target):** GCC/Clang `__attribute__((vector_size(...)))`. Outside rule 5 for that type, listed in the build report, same status as `asm` and `packed`.
- Operations, all lane-wise and each lane one IEEE operation (Q72): `+ - * /`, comparisons returning `mask(N)`, `select(m, a, b)`, `splat(x)`, `fma`, `abs`, `min`/`max` (the `fmin`/`fmax` semantics), `shuffle(a, b, [const idx])`, `load(s: slice(T), i)` / `store(s: slice_mut(T), i, v)` (bounds-checked, with `load_unchecked` in `unsafe`), and `to_array`.
- **Reductions are defined, not left to the compiler.** `reduce_add` sums in a fixed order (a balanced tree over lanes). `reduce_add_ordered` is the left fold. This keeps floating-point results reproducible across portable and extension lowering. See `spec/proposals/floating-point-relaxation.md`.

### Choice C: per-ISA intrinsics as `unsafe` intrinsic declarations
The Q147 mechanism already allows bodiless intrinsic declarations in compiler units. Add `std/simd/x86` and `std/simd/arm` units declaring `_mm256_fmadd_ps(a: vec(f32, 8), ...) -> vec(f32, 8)` with the feature they need. Their lowering is the C intrinsic, available only when the extension lowering is selected.

### Choice D: loop annotation (`pragma(vectorize)`) instead of types
Cheap, and works with the `restrict` proposal, but gives no control of lane width or shuffles. Not a substitute. Can be added later as an item pragma.

## Target features

Add `pragma(target_features("avx2", "fma"))` on a function. It lowers to `__attribute__((target("avx2,fma")))` (GCC, Clang) or is rejected (a family with no equivalent). Calling a function with features the build target does not guarantee is an `unsafe` operation; a safe wrapper checks a `std/target` constant or does runtime dispatch.

## Reservations to make now (even if nothing else is implemented)

- Prelude names `vec`, `mask`, `simd`, `lane`, `select`, `shuffle`, `f16`, `bf16`. A user item with a prelude name is E209 (language §13.1, Q86), so *adding a name later breaks user code*. Reserve them now.
- A layout rule: C-ABI `cinclude` structs that contain vector-typed members are untranslatable (error E402 family) rather than silently wrong.

## Open questions

- Should `N` be fixed at 1 to 64, or should scalable vectors (SVE, RVV) be reserved a separate `svec(T)`? Proposed: reserve the name, do not specify.
- Mask representation: `mask(N)` as an opaque type (portable) versus `vec(iM, N)` all-ones/zero lanes (what hardware gives). Proposed: opaque, with `to_bits`.
