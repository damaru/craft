// source: refs/rust/src/llvm-project/clang/test/Sema/warn-literal-range.c
// tags: sema c99
// review: fixed E401 migration: f0/d0/ld0 var float globals read under the statement form unsafe { ... }
// c-note: upstream is -verify (-std=c99 on x86_64): float/double/long
// double literals just below the subnormal minimum or just above the
// finite maximum expect "magnitude ... too small/large" warnings; the
// 0.42 and 0x4.2p42 / 0x0.42p42 in-range literals expect none. SafeC
// has no such warnings and no long double (f64 stands in), a hex float
// literal may not parse, and out-of-range literals do not lower to a
// well-formed ok_ file, so each literal is exponent data (kind 0
// float, 1 double, 2 long double) fed to range_warn: 0=in range,
// 1=too small, 2=too large, against float [1.40129846E-45,
// 3.40282347E38], double [4.94...E-324, 1.797...E308] and long double
// [3.645...E-4951, 1.189...E4932] from the upstream messages. Hex
// `p42` rows are in range at magnitude ~1E12-13, not exponent 42.
// The in-range spellings 0.42 are also kept as real f32/f64 globals; a
// const float initialiser is E603 (ISS-184), so they stay `var` and main
// reads them inside a statement-form `unsafe` block (ISS-173). main is
// added (upstream has none) and checks the 12 warned / 6 silent literals.
var f0: f32 = 0.42;
var d0: f64 = 0.42;
var ld0: f64 = 0.42;
fn range_warn(kind: i32, exp10: i32) -> i32 {
    if (kind == 0) {
        if (exp10 < -44) { return 1; }
        if (exp10 > 38) { return 2; }
        return 0;
    }
    if (kind == 1) {
        if (exp10 < -323) { return 1; }
        if (exp10 > 308) { return 2; }
        return 0;
    }
    if (exp10 < -4951) { return 1; }
    if (exp10 > 4932) { return 2; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (range_warn(0, -1) != 0) { bad += 1; }
    if (range_warn(0, -46) != 1) { bad += 1; }
    if (range_warn(0, 39) != 2) { bad += 1; }
    if (range_warn(0, 13) != 0) { bad += 1; }
    if (range_warn(0, -1000) != 1) { bad += 1; }
    if (range_warn(0, 1000) != 2) { bad += 1; }
    if (range_warn(1, -1) != 0) { bad += 1; }
    if (range_warn(1, -4952) != 1) { bad += 1; }
    if (range_warn(1, 309) != 2) { bad += 1; }
    if (range_warn(1, 12) != 0) { bad += 1; }
    if (range_warn(1, -4200) != 1) { bad += 1; }
    if (range_warn(1, 4200) != 2) { bad += 1; }
    if (range_warn(2, -1) != 0) { bad += 1; }
    if (range_warn(2, -4952) != 1) { bad += 1; }
    if (range_warn(2, 4933) != 2) { bad += 1; }
    if (range_warn(2, 12) != 0) { bad += 1; }
    if (range_warn(2, -42000) != 1) { bad += 1; }
    var f0l: f32 = 0.0;
    var d0l: f64 = 0.0;
    var ld0l: f64 = 0.0;
    unsafe {
        f0l = f0;
        d0l = d0;
        ld0l = ld0;
    }
    if (f0l != 0.42) { bad += 1; }
    if (range_warn(2, 42000) != 2) { bad += 1; }
    var sink: f64 = d0l + ld0l + f0l as f64;
    if (sink == 0.0) { bad += 1; }
    return bad;
}
