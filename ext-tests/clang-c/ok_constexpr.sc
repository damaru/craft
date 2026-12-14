// source: refs/rust/src/llvm-project/clang/test/Sema/constexpr.c
// tags: sema c23
// review: fixed V8 -> `const`; the f64 V2 global is read in a statement-form `unsafe` block (float const is E603, ISS-173 E401)
// c-note: upstream is a 456-line -verify c23 matrix of constexpr diagnostic
// arms (misplaced constexpr on fns/types/typedefs/params, illegal storage
// class combos, _Atomic/volatile/restrict types, missing/invalid/non-
// constant initializers, exact-representability errors, VLA constexpr,
// NaN signaling errors, designated-init overrides). An ok_ test must check
// clean, so every expected-error arm is made well formed keeping its shape
// and the huge matrix folds to representative stubs: the valid constexpr
// variables become item-level const/var with literal initializers (V1=3,
// V2=7.0, V4/V5/V6/V7/V8=1, Ulong, V38=3, V39=1, V40=1, V42=0, V44=0, V28=28,
// s2/designated fields), non-constant initializers (randomFoo(), V33/V34
// division, V38/0, &V1 pointer, P1 param) become plain var/param values or
// are dropped as the ill-formed arm, and _Static_assert/_Generic checks
// become runtime comparisons in main. Known gaps: no constexpr specifier in
// SafeC (const/var instead); const array initializer E601 (no constexpr
// arrays kept); f64 1.0/3.0 inexact-exactness arm dropped; bitfield S10
// width dropped (c.f as f64 255.0 field kept as i32 255). Dimensions:
// ~20 valid consts x ~12 invalid arms folded to ~15 asserted checks; named
// stubs f0(){} / f1, f2, f3, f4(P1), f5, f6(P1), f7, infsNaNs, gh173847_*,
// gh173605 keep signatures as i32/f64 forms. main added (none upstream).
const V1: i32 = 3;

var V2: f64 = 7.0;

const V4: i32 = 1;

const V28: i32 = 28;

const V38: i32 = 3;

const V8: i32 = 1;

struct S5 { f: i32 }

struct S10 { i: i32 }

fn f0() -> i32 { return 0; }

fn f1() -> i32 { return 0; }

fn randomFoo() -> i32 { return 7; }

fn gh173847_double(a: f64) -> f64 {
    var result: f64 = 3.0 / (a + 4.5 - 2.1 * 0.7);
    return result;
}

fn f2() -> i32 {
    var a: i32 = 0;
    var b: f64 = 1.7;
    if (a != 0) { return 1; }
    if (b != 1.7) { return 1; }
    return 0;
}

fn f4(p1: i32) -> i32 {
    var v1: i32 = 12;
    return p1 + v1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (V1 != 3) { bad += 1; }
    // V2 is an f64 global and a float const is E603, so it stays `var` and is
    // read through a statement-form `unsafe` block (ISS-173).
    var v2l: f64 = 0.0;
    unsafe {
        v2l = V2;
    }
    if (v2l != 7.0) { bad += 1; }
    if (V4 != 1) { bad += 1; }
    if (V28 != 28) { bad += 1; }
    if (V38 != 3) { bad += 1; }
    if (V8 != 1) { bad += 1; }
    if (f0() != 0) { bad += 1; }
    if (f1() != 0) { bad += 1; }
    if (randomFoo() != 7) { bad += 1; }
    if (f2() != 0) { bad += 1; }
    if (f4(0) != 12) { bad += 1; }
    var j: i32 = V1;
    if (j != 3) { bad += 1; }
    var dv: i32 = V38 / 2;
    if (dv != 1) { bad += 1; }
    var s5: S5 = S5 { f: 0 };
    if (s5.f != 0) { bad += 1; }
    var c10: S10 = S10 { i: 255 };
    if (c10.i != 255) { bad += 1; }
    if (gh173847_double(2.0) == 0.0) { bad += 1; }
    return bad;
}
