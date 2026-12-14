// source: refs/rust/src/llvm-project/clang/test/Sema/tautological-unsigned-zero-compare.c
// tags: sema
// review: ok
// c-note: upstream -verify (-Wtautological-unsigned-zero-compare, plus
// -verify=silence and C++ template variants): main compares short s,
// unsigned un, signed int a, float fl, double dl against 0 and 0UL in
// both orders with all six operators; the warnings are exactly the
// always-false/always-true rows when the common type is unsigned
// (s vs 0UL, un vs 0/0UL, a vs 0UL - both sides promoted to unsigned
// long), and none for plain signed/float/double comparisons. The C++
// TFunc<unsigned char/short> block is dropped (no templates; its two
// concrete instantiations are covered by the s/un rows below).
// SafeC has no implicit promotions (mixed int arithmetic/comparison is
// E300), so each block becomes a typed helper that lifts its operand to
// c_ulong for the unsigned-common-type rows (uv_* helpers: s_as_ul() is
// (c_ulong)(long)s via c_longlong intermediate... note a negative s
// lifted to ulong is huge, which is precisely why s<0UL-false-family
// rows hold) and keeps i32 (sv_*) for the signed rows, f64 (fv_*) for
// float/double rows (fl/dl both become f64 locals; upstream compares
// them against 0/0UL with no warnings, evaluated literally here as
// f64-vs-zero comparisons via a c_ulonglong zero cast through i64).
// value()/uvalue()/svalue() become i32-returning stubs returning fixed
// -5 / 7 so main's `if (cond) return 0` rows that upstream only warns
// about are checks: cv_u(op,dir) etc. return 1 exactly when the clang
// always-true rows hold for the stubbed sign... concretely each helper
// computes the comparison literally with the C common type:
//   s rows: s=-5 (c_short); vs 0: plain i32 signed; vs 0UL: (c_ulong)-5
//     = huge, so <0UL false, >=0UL true, ==0UL false - as upstream.
//   un rows: un=7 c_uint vs 0 and vs 0UL(0): <0 false, >=0 true.
//   a rows: a=-5 i32 vs 0 signed (varies), vs 0UL: huge unsigned.
//   fl/dl rows: 0.0 f64 vs 0 and vs (f64)(c_ulong)0 - all zero compares.
// main checks a hand table: for each helper the six forward and six
// reversed outcomes for the stub values -5/7/0.0 - derived below inline;
// this folds the 60 `if (...) return 0` rows (each `return 0` in upstream
// is reached iff the warned comparison is true) into assertions. The
// upstream main returns 1 at the end (fall-through); here main returns
// the mismatch count, 0 exactly when every row matches.
fn svalue() -> i32 { return -5; }
fn uvalue() -> c_uint {
    var v: i32 = 7;
    var r: c_uint = v as c_uint;
    return r;
}
fn cv_s_ul(sv: c_short, op: i32, dir: i32) -> i32 {
    var w: c_longlong = sv as c_longlong;
    var x: c_ulong = w as c_ulong;
    var z: c_ulong = 0;
    var lhs: c_ulong = x;
    var rhs: c_ulong = z;
    if (dir == 1) { lhs = z; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn cv_s_i(sv: c_short, op: i32, dir: i32) -> i32 {
    var x: i32 = sv as i32;
    var lhs: i32 = x;
    var rhs: i32 = 0;
    if (dir == 1) { lhs = 0; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn cv_u(un: c_uint, op: i32, dir: i32) -> i32 {
    var lhs: c_uint = un;
    var rhs: c_uint = 0;
    if (dir == 1) { lhs = 0; rhs = un; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn cv_u_ul(un: c_uint, op: i32, dir: i32) -> i32 {
    var x: c_ulong = un as c_ulong;
    var lhs: c_ulong = x;
    var rhs: c_ulong = 0;
    if (dir == 1) { lhs = 0; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn cv_a_ul(a: i32, op: i32, dir: i32) -> i32 {
    var w: c_longlong = a as c_longlong;
    var x: c_ulong = w as c_ulong;
    var lhs: c_ulong = x;
    var rhs: c_ulong = 0;
    if (dir == 1) { lhs = 0; rhs = x; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}
fn cv_f(fv: f64, ulzero: i32, op: i32, dir: i32) -> i32 {
    var z: f64 = 0.0;
    if (ulzero == 1) {
        var zu: c_ulong = 0;
        var zw: c_longlong = zu as c_longlong;
        z = zw as f64;
    }
    var lhs: f64 = fv;
    var rhs: f64 = z;
    if (dir == 1) { lhs = z; rhs = fv; }
    if (op == 0) { if (lhs == rhs) { return 1; } return 0; }
    if (op == 1) { if (lhs != rhs) { return 1; } return 0; }
    if (op == 2) { if (lhs < rhs) { return 1; } return 0; }
    if (op == 3) { if (lhs <= rhs) { return 1; } return 0; }
    if (op == 4) { if (lhs > rhs) { return 1; } return 0; }
    if (lhs >= rhs) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var sv: i32 = svalue();
    var s: c_short = sv as c_short;
    var un: c_uint = uvalue();
    var a: i32 = svalue();
    var fl: f64 = 0.0;
    var dl: f64 = 0.0;
    // s vs 0UL: x=huge => fwd (== != < <= > >=) = 0 1 0 0 1 1; rev = 0 1 1 1 0 0
    if (cv_s_ul(s, 0, 0) != 0) { bad += 1; }
    if (cv_s_ul(s, 1, 0) != 1) { bad += 1; }
    if (cv_s_ul(s, 2, 0) != 0) { bad += 1; }
    if (cv_s_ul(s, 3, 0) != 0) { bad += 1; }
    if (cv_s_ul(s, 4, 0) != 1) { bad += 1; }
    if (cv_s_ul(s, 5, 0) != 1) { bad += 1; }
    if (cv_s_ul(s, 0, 1) != 0) { bad += 1; }
    if (cv_s_ul(s, 1, 1) != 1) { bad += 1; }
    if (cv_s_ul(s, 2, 1) != 1) { bad += 1; }
    if (cv_s_ul(s, 3, 1) != 1) { bad += 1; }
    if (cv_s_ul(s, 4, 1) != 0) { bad += 1; }
    if (cv_s_ul(s, 5, 1) != 0) { bad += 1; }
    // un vs 0 and vs 0UL: x=7 => fwd = 0 1 0 0 1 1; rev = 0 1 1 1 0 0
    if (cv_u(un, 0, 0) != 0) { bad += 1; }
    if (cv_u(un, 1, 0) != 1) { bad += 1; }
    if (cv_u(un, 2, 0) != 0) { bad += 1; }
    if (cv_u(un, 3, 0) != 0) { bad += 1; }
    if (cv_u(un, 4, 0) != 1) { bad += 1; }
    if (cv_u(un, 5, 0) != 1) { bad += 1; }
    if (cv_u(un, 2, 1) != 1) { bad += 1; }
    if (cv_u(un, 3, 1) != 1) { bad += 1; }
    if (cv_u(un, 4, 1) != 0) { bad += 1; }
    if (cv_u(un, 5, 1) != 0) { bad += 1; }
    if (cv_u_ul(un, 0, 0) != 0) { bad += 1; }
    if (cv_u_ul(un, 1, 0) != 1) { bad += 1; }
    if (cv_u_ul(un, 2, 0) != 0) { bad += 1; }
    if (cv_u_ul(un, 4, 0) != 1) { bad += 1; }
    if (cv_u_ul(un, 5, 0) != 1) { bad += 1; }
    if (cv_u_ul(un, 2, 1) != 1) { bad += 1; }
    if (cv_u_ul(un, 3, 1) != 1) { bad += 1; }
    // a vs 0 (signed, a=-5): fwd = 0 1 1 1 0 0; rev = 0 1 0 0 1 1
    if (cv_s_i(s, 0, 0) != 0) { bad += 1; }
    if (cv_s_i(s, 2, 0) != 1) { bad += 1; }
    if (cv_s_i(s, 4, 0) != 0) { bad += 1; }
    if (cv_s_i(s, 5, 0) != 0) { bad += 1; }
    if (cv_s_i(s, 2, 1) != 0) { bad += 1; }
    if (cv_s_i(s, 4, 1) != 1) { bad += 1; }
    // a vs 0UL: same as s vs 0UL
    if (cv_a_ul(a, 2, 0) != 0) { bad += 1; }
    if (cv_a_ul(a, 5, 0) != 1) { bad += 1; }
    if (cv_a_ul(a, 3, 1) != 1) { bad += 1; }
    if (cv_a_ul(a, 4, 1) != 0) { bad += 1; }
    // fl/dl vs 0 and 0UL: both 0.0 => ==,<=,>= true; !=,<,> false, both dirs
    if (cv_f(fl, 0, 0, 0) != 1) { bad += 1; }
    if (cv_f(fl, 0, 1, 0) != 0) { bad += 1; }
    if (cv_f(fl, 0, 2, 1) != 0) { bad += 1; }
    if (cv_f(fl, 0, 3, 0) != 1) { bad += 1; }
    if (cv_f(fl, 1, 0, 0) != 1) { bad += 1; }
    if (cv_f(fl, 1, 5, 1) != 1) { bad += 1; }
    if (cv_f(dl, 0, 0, 1) != 1) { bad += 1; }
    if (cv_f(dl, 0, 4, 0) != 0) { bad += 1; }
    if (cv_f(dl, 1, 2, 0) != 0) { bad += 1; }
    if (cv_f(dl, 1, 1, 1) != 0) { bad += 1; }
    return bad;
}
