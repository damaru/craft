# Proposal: Deterministic IEEE-754 Compile-Time Floating-Point Support

Status: **Adopted and implemented (2026-12-20)** — `pragma(comptime_float)` and `CV_FLOAT` evaluation implemented in `compiler/src/ct/` (`ct/ok_comptime_float.sc`).
Target phase: **Post-M8 (`link-bindings` follow-up — Tier 6, order #23)** — purely additive; wait until M8 bundles CORE-MATH so `comptime fn` and runtime math share the exact same C99 implementation.
Amends: `spec/comptime-requirements.md` §2 (CR-2); `spec/language.md` §3.2 (Q46, Q119); `spec/rules.md` §C.5.

---

## 1. Problem

`spec/comptime-requirements.md` (CR-2) and `spec/language.md` (Q46) currently exclude floating-point computation from `comptime fn` (allowing only basic constant folding in `const` declarations via Q119, while passing floats as opaque tokens in macros).

In a systems programming language, this blocks several bread-and-butter compile-time use cases:
- **Precomputed lookup tables:** sine/cosine/FFT twiddle tables, sRGB-to-linear gamma curves, polynomial/minimax approximations, audio window functions (Hann/Hamming).
- **Unit-checked physical/engineering constants:** computing derived `f64`/`f32` constants (filter coefficients, PID gains, matrix projections) in `comptime fn` without resorting to external Python scripts + `meta.embed`.
- **Generic comptime helpers:** `comptime fn` helpers parameterized by numeric type `T` break when instantiated with `f32`/`f64`.

The original concern for excluding comptime floats was **cross-compilation determinism** (avoiding host-libm or x87/FMA contraction differences between host and target). However, SafeC has *already solved this exact problem* for runtime floats via:
1. Strict IEEE-754 binary32/binary64 semantics with `#pragma STDC FP_CONTRACT OFF` (`spec/modules-and-tooling.md` §5, Q203), and
2. Bundled, correctly-rounded **CORE-MATH** C99 implementations (`spec/bindings.md` §5)!

---

## 2. Design

Enable **deterministic IEEE-754 `f32` and `f64` evaluation inside `comptime fn`** while keeping floats strictly **excluded from `by proof`** (`rules.md` §C.5):

### 2.1 Deterministic Semantics (Host-Independent)
1. **Arithmetic (`+`, `-`, `*`, `/`, unary `-`, comparisons, casts `as`):**
   - Evaluated in exact IEEE-754-2008 binary32 (`f32`) / binary64 (`f64`), round-to-nearest-even, **no FMA contraction** (matching Q203 and `src/ct/fold_float.c` for Q119).
   - NaN canonicalization at comptime: any operation producing a NaN produces the canonical quiet NaN bit pattern (`0x7FC00000` for `f32`, `0x7FF8000000000000` for `f64`), guaranteeing bit-identical `.sci` constants and C99 hex-float literals across all hosts (x86_64, ARM64, RISC-V).
   - Note: `f32`/`f64` values remain forbidden as **generic `const` type arguments** (just as floats do not satisfy `Eq`/`Ord`) to keep type equality cleanly decidable.
2. **Transcendental functions (`std/math` in `comptime fn`):**
   - Allow calling pure `std/math` functions (`sin`, `cos`, `tan`, `exp`, `log`, `pow`, `sqrt`, `floor`, `ceil`, `fma`) inside `comptime fn`, evaluated directly via SafeC's bundled **CORE-MATH** C99 implementation (which is 0.5-ULP correctly rounded and bit-identical across every host and target!).
3. **C99 Emission:**
   - Emit computed comptime float constants using C99 **hexadecimal floating-point literals** (`0x1.921fb54442d18p+1`) or exact bit patterns (for NaN/Inf/-0.0), guaranteeing zero decimal-rounding drift between the compiler and the C99 compiler!
4. **Proof Core Unchanged (`rules.md` §C.5):**
   - `f32` and `f64` remain **strictly banned** from `by proof` and `safec --judge` (zero impact on the verification TCB).

---

## 3. Proposed Specification Changes

1. **`spec/comptime-requirements.md` (Amends CR-2) & `spec/language.md` §3.2 (Amends Q46):**
   - Permit `f32` and `f64` values, arithmetic, comparisons, casts, and bundled CORE-MATH `std/math` calls inside `comptime fn` under strict IEEE-754 round-to-nearest-even (no contraction) with canonical quiet NaNs.
   - Retain the ban on `f32`/`f64` as `const` generic type arguments (`struct S(const X: f64)` remains E505) and in `by proof` (`rules.md` §C.5).
2. **`spec/modules-and-tooling.md` §2.1:** Record folded float constants in `.sci` as exact IEEE-754 hex bit patterns (`(f32 0x...)` / `(f64 0x...)`).

---

## 4. Examples

```safec
use math = include(std/math.sc);

comptime fn make_sin_table(const N: usize) -> [N]f32 {
    var tbl: [N]f32;
    for i in 0..N {
        const angle = (2.0 * 3.14159265358979323846 * (i as f64)) / (N as f64);
        tbl[i] = math.sin(angle) as f32; // Bit-identical via bundled CORE-MATH!
    }
    return tbl;
}

const SIN_256: [256]f32 = make_sin_table(256);
```

---

## 5. Compatibility, Migration & Open Questions

- **Compatibility:** Purely additive; existing float constant folding (`Q119`) and opaque float tokens in macros continue to work identically.
- **Open Question:** Should `comptime` float evaluation be unaffected by `pragma(fp(contract))` / `pragma(fp(reassoc))`? Recommendation: yes—`comptime` always uses strict IEEE-754 + CORE-MATH so compile-time tables and `.sci` constants are 100% reproducible regardless of unit FP relaxation pragmas.
