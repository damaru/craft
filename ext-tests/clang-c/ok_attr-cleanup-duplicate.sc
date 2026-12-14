// source: refs/rust/src/llvm-project/clang/test/Sema/attr-cleanup-duplicate.c
// tags: sema
// review: ok
// c-note: upstream is -verify (issue #207785): duplicate cleanup attributes
// warn (all but last ignored) and cleanup functions with the wrong pointer
// parameter type error. SafeC has no cleanup attribute, so the attributes are
// dropped and the locals kept: f1 takes the ptr descriptor c_uint (unsigned *
// in C) reduced to i32 since ptr parameters do not lower, the implicit-int
// `baz8;` in b1 becomes a typed `var baz8: i32 = 0;` (the same shape b2 already
// has), and f2..f4 keep their double* parameter as f64. main is added for run
// mode; the C test has none (b1..b5 are never called, f2..f4 are declarations
// given empty bodies).
fn f1(x: i32) -> void { }
fn b1() -> void {
    var baz8: i32 = 0;
}
fn b2() -> void {
    var baz8: i32 = 0;
}
fn f2(x: f64) -> void { }
fn f3(x: f64) -> void { }
fn f4(x: f64) -> void { }
fn b3() -> void {
    var x: f64 = 0.0;
}
fn b4() -> void {
    var x: f64 = 0.0;
}
fn b5() -> void {
    var x: f64 = 0.0;
}
fn main() -> i32 {
    f1(0);
    return 0;
}
