// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/951106-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 option dropped. f has implicit int return and
// c-note: falls off the end in C; a return 0 is added. g is an implicit
// c-note: declaration in C and becomes an extern declaration.
extern "C" {
    fn g(a: f64, b: i32, c: f64) -> i32;
}
fn f(a: f64, b: f64) -> i32 {
    var r: i32 = g(a, 0, b);
    return 0;
}
