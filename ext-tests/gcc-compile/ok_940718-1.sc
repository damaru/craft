// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/940718-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __attribute__((const)) on log is dropped; exp is an
// c-note: implicit declaration normalised to extern f64 -> f64. The
// c-note: K&R-style f has implicit int return, gaining a return 0.
extern "C" {
    fn log(x: f64) -> f64;
    fn exp(x: f64) -> f64;
}
fn f(x: f64) -> i32 {
    while (true) {
        exp(log(x));
    }
    return 0;
}
