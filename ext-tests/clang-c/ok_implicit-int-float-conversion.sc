// source: refs/rust/src/llvm-project/clang/test/Sema/implicit-int-float-conversion.c
// tags: sema
// review: ok
// c-note: upstream is -verify: expected warnings are about implicit
// int->float conversions changing value (222222222222L -> 222222221312 in
// float) and, in the NONCONST run, long->float / int->float may-lose-precision.
// SafeC has no implicit conversions and integer-to-float casts of literals
// are E314, so every conversion is explicit and routed through a typed
// local or helper: wide literals are written as f64 literals (222222222222.0,
// which is in range as a float literal) and narrowed with `as f32`, and a
// non-constant long becomes c_longlong converted via f64. The #ifdef NONCONST
// branch is folded in (its statements are the same explicit casts). The
// unrounded `22222222 + 22222223` constant case is kept in integer form in
// main (44444445 round-trips through f32 to 44444444, checked there).
// main is added (the C test has none).
fn to_f32(v: f64) -> f32 {
    return v as f32;
}

fn testReturn(a: c_longlong, b: f32) -> c_longlong {
    var s: f32 = (a as f64) as f32 + b;
    return s as c_longlong;
}

fn testAssignment() -> i32 {
    var f: f32 = 222222.0;
    var b: f64 = 222222222222.0;
    var ff: f32 = to_f32(222222222222.0);
    var ffff: f32 = to_f32(222222222222.0);
    var l: c_longlong = 0;
    var fff: f32 = (l as f64) as f32;
    if (f == 0.0) { return 1; }
    if (b == 0.0) { return 1; }
    if (ff == 0.0) { return 1; }
    if (ffff == 0.0) { return 1; }
    if (fff == 1.0) { return 1; }
    return 0;
}

fn testExpression() -> i32 {
    var a: f32 = 0.0;
    var b: f32 = to_f32(222222222222.0) + a;
    var g: f32 = 22222222.0 + 22222222.0;
    var c: i32 = 44444445;
    var i: i32 = 0;
    var d: f32 = (i as f64) as f32 + a;
    var e: f64 = 0.0;
    var f: f64 = (i as f64) + e;
    if (b == 0.0) { return 1; }
    if (g == 0.0) { return 1; }
    if (c != 44444445) { return 1; }
    if (d == 1.0) { return 1; }
    if (f == 1.0) { return 1; }
    return 0;
}

fn testCNarrowing() -> i32 {
    var a: f32 = to_f32(222222222222.0);
    var b: c_longlong = 0;
    var c: f32 = (b as f64) as f32;
    if (a == 0.0) { return 1; }
    if (c == 1.0) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var ll: c_longlong = 0;
    if (testReturn(ll, 0.0) != 0) { bad += 1; }
    bad += testAssignment();
    bad += testExpression();
    bad += testCNarrowing();
    var rounded: f32 = to_f32(222222222222.0);
    if (rounded == 222222221312.0) {
        bad += 0;
    } else {
        bad += 1;
    }
    var civ: i32 = 44444445;
    var cf: f32 = (civ as f64) as f32;
    if (cf == 44444444.0) {
        bad += 0;
    } else {
        bad += 1;
    }
    return bad;
}
