# Proposal: Numeric & Collection Ergonomic Helpers (`Vec.filled`, Slice/Math Methods)

Status: **Implemented** — helpers live in `std/vec`, `std/slice`, the prelude integer/float method tables, and are covered by `stdlib/ok_std_numeric_collection_helpers`.
Amends/relates: `spec/lib/vec.md`, `spec/lib/slice.md`, `spec/lib/math.md`, `compiler/std/vec.craft`, `compiler/std/slice.craft`, `compiler/std/math.craft`.
Motivation: Numerical and systems programs (such as `examples/llm/llm.craft`) currently write repetitive manual initialization loops (`zeros_f32(n)`, `filled_u32(n, v)`) and verbose free-function calls for basic operations. Adding small, zero-overhead convenience constructors and numeric methods to `std/vec`, `std/slice`, and `std/math` eliminates boilerplate without adding language complexity.

---

## 1. `std/vec` Constructors & Bulk Operations

Add to `compiler/std/vec.craft`:

```craft
// Allocate a Vec of length `n` filled with copies of `val`.
pub fn Vec(T: type).filled(n: usize, val: T) -> Vec(T) where Copy(T);

// Allocate a Vec copied from an existing slice.
pub fn Vec(T: type).from_slice(s: []T) -> Vec(T) where Copy(T);

// Overwrite all existing elements [0..self.len()) with `val`.
pub fn Vec(T: type).fill(self: ^Vec(T), val: T) -> void where Copy(T);

// Resize to `new_len`, truncating or pushing copies of `val`.
pub fn Vec(T: type).resize(self: ^Vec(T), new_len: usize, val: T) -> void where Copy(T);

// Clear length to 0 while retaining allocated capacity.
pub fn Vec(T: type).clear(self: ^Vec(T)) -> void;
```

### Example (`examples/llm/llm.craft`)
```craft
// Before:
fn zeros_f32(n: usize) -> vlib.Vec(f32) {
    var dst: vlib.Vec(f32) = vlib.Vec.with_capacity(n);
    var i: usize = 0;
    while i < n { dst.push(0.0); i = i + 1; }
    return dst;
}

// After:
const grads = vlib.Vec(f32).filled(total, 0.0);
```

---

## 2. `std/slice` Bulk Helpers

Add to `compiler/std/slice.craft`:

```craft
pub fn fill(T: type, dst: ^[]T, val: T) -> void where Copy(T);
pub fn copy_from_slice(T: type, dst: ^[]T, src: []T) -> void where Copy(T); // traps if dst.len != src.len
pub fn swap(T: type, s: ^[]T, i: usize, j: usize) -> void;
```

---

## 3. Numeric Convenience Methods (`f32`, `f64`, integers)

Add standard clamping and comparison helpers to prelude/ints & `std/math`:

```craft
// On all integer and float types (prelude/ints.craft, std/math.craft):
pub fn T.min(self: T, other: T) -> T;
pub fn T.max(self: T, other: T) -> T;
pub fn T.clamp(self: T, lo: T, hi: T) -> T;

// Float convenience methods (std/math.craft):
pub fn f32.abs(self: f32) -> f32;
pub fn f32.sqrt(self: f32) -> f32;
pub fn f32.exp(self: f32) -> f32;
pub fn f32.ln(self: f32) -> f32;
pub fn f64.abs(self: f64) -> f64;
pub fn f64.sqrt(self: f64) -> f64;
pub fn f64.exp(self: f64) -> f64;
pub fn f64.ln(self: f64) -> f64;
```

Float `min`/`max` follow IEEE 754 `fmin`/`fmax` (deterministic NaN handling) and lower directly to `libm` / builtins.

---

## 4. Compatibility & Safety
- All additions are 100% safe Craft, purely additive, and require no grammar or compiler changes (except verifying `T.min`/`T.max` method resolution on primitive types).
- `Vec.filled` pre-allocates `with_capacity(n)` once, avoiding intermediate reallocations.
