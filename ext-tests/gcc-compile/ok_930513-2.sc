// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930513-2.c
// tags: portable c89
// c-note: the bound declaration double g() becomes an extern C
// c-note: declaration; the K&R double parameter is typed and is a
// c-note: var parameter because the body assigns to it. f
// c-note: (implicit int) adds a fall-off return 0.
extern "C" {
    fn g() -> f64;
}
fn f(var x: f64) -> i32 {
    x = 0.85;
    while (g() < x) {
    }
    return 0;
}
