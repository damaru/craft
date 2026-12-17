// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960829-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 option dropped. f and g have implicit types in
// c-note: C; g becomes an extern declaration and f an i32 function
// c-note: falling off the end, so a return 0 is added.
extern "C" {
    fn g(a: i32, b: f64, c: f64, d: f64, e: f64) -> i32;
}
fn f() -> i32 {
    var r: i32 = g(0, 0.0, 0.0, 0.0, 0.0);
    return 0;
}
