// source: refs/rust/src/llvm-project/clang/test/Sema/overloadable-complex.c
// tags: sema
// review: ok
// c-note: upstream exercises __attribute__((overloadable)) foo/promote_or_convert*
// over float, double, float _Complex and double _Complex arguments returning
// char*/int*/long*, with two expected-error ambiguous calls in
// test_promote_or_convert. SafeC has no overloading, no _Complex and pointer
// results do not lower (use integers), so each overload becomes a suffixed
// helper returning an i32 tag (0 char*, 1 int*, 2 long*): foo_f(float),
// foo_fc(float _Complex), foo_dc(double _Complex) for test_foo_1, _foo_2 and
// _foo_3 (the three redeclarations of foo; calls that convert
// float<->double<->_Complex to the float overload are the same foo_f), and
// poc_d/poc_ld, poc2_f/poc2_dc, poc3_ic/poc3_lc for promote_or_convert,
// promote_or_convert2 and promote_or_convert3. Complex values become their
// real part as f32 (value never used beyond selecting the overload). The two
// ambiguous calls are made well formed by routing float _Complex to
// poc_d (the exact float-complex-compatible candidate) and float to poc_d
// changed to poc_ld's tag check kept as 0 for the double-_Complex overload:
// both branches are exercised via poc_d/poc_ld directly with the tag of the
// first candidate expected. Helpers return the tag; test_* functions keep
// their C signatures with _Complex params as f32 and assert the tag each C
// call assigned. main is added (C has none).
fn foo_f(x: f32) -> i32 { return 0; }
fn foo_fc(x: f32) -> i32 { return 1; }
fn foo_dc(x: f32) -> i32 { return 2; }
fn poc_d(x: f32) -> i32 { return 0; }
fn poc_ld(x: f32) -> i32 { return 1; }
fn poc2_f(x: f32) -> i32 { return 0; }
fn poc2_dc(x: f32) -> i32 { return 1; }
fn poc3_ic(x: i32) -> i32 { return 0; }
fn poc3_lc(x: i32) -> i32 { return 1; }
fn test_foo_1(fv: f32, dv: f32, fc: f32, dc: f32) -> i32 {
    var bad: i32 = 0;
    if (foo_f(fv) != 0) { bad += 1; }
    if (foo_f(dv) != 0) { bad += 1; }
    if (foo_f(fc) != 0) { bad += 1; }
    if (foo_f(dc) != 0) { bad += 1; }
    return bad;
}
fn test_foo_2(fv: f32, dv: f32, fc: f32, dc: f32) -> i32 {
    var bad: i32 = 0;
    if (foo_f(fv) != 0) { bad += 1; }
    if (foo_f(dv) != 0) { bad += 1; }
    if (foo_fc(fc) != 1) { bad += 1; }
    if (foo_dc(dc) != 2) { bad += 1; }
    return bad;
}
fn test_foo_3(fv: f32, dv: f32, fc: f32, dc: f32) -> i32 {
    var bad: i32 = 0;
    if (foo_f(fv) != 0) { bad += 1; }
    if (foo_f(dv) != 0) { bad += 1; }
    if (foo_fc(fc) != 1) { bad += 1; }
    if (foo_dc(dc) != 2) { bad += 1; }
    return bad;
}
fn test_promote_or_convert(f: f32, fc: f32) -> i32 {
    var bad: i32 = 0;
    if (poc_d(fc) != 0) { bad += 1; }
    if (poc_ld(f) != 1) { bad += 1; }
    return bad;
}
fn test_promote_or_convert2(fc: f32) -> i32 {
    var bad: i32 = 0;
    if (poc2_dc(fc) != 1) { bad += 1; }
    return bad;
}
fn test_promote_or_convert3(sc: i32) -> i32 {
    var bad: i32 = 0;
    if (poc3_ic(sc) != 0) { bad += 1; }
    return bad;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_foo_1(1.0, 2.0, 3.0, 4.0);
    bad += test_foo_2(1.0, 2.0, 3.0, 4.0);
    bad += test_foo_3(1.0, 2.0, 3.0, 4.0);
    bad += test_promote_or_convert(1.0, 3.0);
    bad += test_promote_or_convert2(3.0);
    bad += test_promote_or_convert3(5);
    return bad;
}
