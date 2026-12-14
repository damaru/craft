// source: refs/rust/src/llvm-project/clang/test/C/C11/n1391.c
// tags: conformance c11
// review: ok
// c-note: upstream is FileCheck-only: (_Bool) conversions of -0.0, +inf,
// -inf and NaN must give false / true / true / true (each ret i32 1 via the
// ternary). SafeC: bool locals do not lower (i32 0/1) and literal casts
// like `0.0 as bool` are the E314 family (typed local/helper; whole-number
// vs type mismatch), so each (_Bool)x becomes a helper to_bool(f32)->i32
// doing `v != 0.0` on a typed param (0.0 covers -0.0, inf and NaN are
// != 0.0). The infinities and NaN are computed as 1.0/0.0 and 0.0/0.0 at
// run time rather than written as literals (division by zero of floats is
// not the trapping integer case). Each C function keeps its shape returning
// the ternary on the helper result. main is added (C has none) and checks
// all four return 1.
fn to_bool(v: f32) -> i32 {
    if (v != 0.0) {
        return 1;
    }
    return 0;
}

fn neg_zero() -> i32 {
    var nz: f32 = -0.0;
    if (to_bool(nz) != 0) {
        return -1;
    }
    return 1;
}

fn pos_inf() -> i32 {
    var one: f32 = 1.0;
    var zero: f32 = 0.0;
    var inf: f32 = one / zero;
    if (to_bool(inf) != 0) {
        return 1;
    }
    return -1;
}

fn neg_inf() -> i32 {
    var one: f32 = 1.0;
    var zero: f32 = 0.0;
    var ninf: f32 = -one / zero;
    if (to_bool(ninf) != 0) {
        return 1;
    }
    return -1;
}

fn nan() -> i32 {
    var zero: f32 = 0.0;
    var n: f32 = zero / zero;
    if (to_bool(n) != 0) {
        return 1;
    }
    return -1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (neg_zero() != 1) { bad += 1; }
    if (pos_inf() != 1) { bad += 1; }
    if (neg_inf() != 1) { bad += 1; }
    if (nan() != 1) { bad += 1; }
    return bad;
}
