// source: refs/rust/src/llvm-project/clang/test/Sema/const-init.c
// tags: sema c23
// review: fixed inf1/inf3 -> `const`; g_inf is read in a statement-form `unsafe` block (float const is E603, ISS-173 E401)
// c-note: upstream is -fsyntax-only -verify -std=c23 with 3 arms:
// const _Bool inf1 = (1.0/0.0 == __builtin_inf()) (well formed),
// constexpr _Bool inf2 same init (expected-error division by zero
// in constexpr), constexpr _Bool inf3 = __builtin_inf() ==
// __builtin_inf() (well formed). An ok_ test must check clean and
// SafeC has no constexpr specifier (const/var instead) and no
// __builtin_inf (no SafeC form that lowers: extern __builtin_nan
// emits an undefined `nan` symbol), so: bool locals do not lower
// (i32 0/1) — inf1/inf2/inf3 become i32 vars holding the folded
// predicate values; the constexpr inf2 arm is made well formed by
// dropping the specifier (plain var with the same initializer
// shape) rather than keeping the ill-formed constexpr; infinity
// is `1.0 / 0.0` via a helper (call-initialized item var is not
// constant, so globals use the literal expression 1.0/0.0 —
// verified to build). Predicate via helpers: eq() is float ==
// against a variable (lowers; probe-verified), isinf via
// threshold/ordering checks because float ==/!= against a
// variable do not lower correctly for all cases. main added
// (C test has none).
fn isinf_h(x: f64) -> i32 {
    if (1.0e308 < x) { return 1; }
    if (x < -1.0e308) { return 1; }
    return 0;
}

fn eq_h(a: f64, b: f64) -> i32 {
    if (a == b) { return 1; }
    return 0;
}

const inf1: i32 = 1;

const inf3: i32 = 1;

var g_inf: f64 = 1.0 / 0.0;

fn main() -> i32 {
    var bad: i32 = 0;
    var inf_a: f64 = 0.0;
    // a float is E603 in compile-time code, so g_inf stays `var` and is read
    // through a statement-form `unsafe` block (ISS-173).
    unsafe {
        inf_a = g_inf;
    }
    var inf_b: f64 = 1.0 / 0.0;
    var inf1v: i32 = eq_h(inf_a, inf_b);
    var inf2v: i32 = inf1v;
    var inf3v: i32 = eq_h(inf_a, inf_b);
    if (inf1v != 1) { bad += 1; }
    if (inf2v != 1) { bad += 1; }
    if (inf3v != 1) { bad += 1; }
    if (inf1 != 1) { bad += 1; }
    if (inf3 != 1) { bad += 1; }
    if (isinf_h(inf_a) != 1) { bad += 1; }
    if (isinf_h(1.0) != 0) { bad += 1; }
    return bad;
}
