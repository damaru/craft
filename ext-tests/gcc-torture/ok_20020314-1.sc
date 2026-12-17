// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020314-1.c
// tags: portable c89 needs-libc
// c-note: alloca(16) only feeds the unused pointer parameter of f, so the
// c-note: local pointer is null; f and g take f64 and void* arguments.
use libc = cinclude("stdlib.h");
fn f(a: ptr void, y: f64) -> void {
}
fn g(a: f64, b: f64, c: f64, d: f64) -> f64 {
    var x: f64 = a + b;
    var y: f64 = c * d;
    var p: ptr void = null;
    f(p, y);
    var z: f64 = x * y * a;
    return z + b;
}
fn main() -> i32 {
    var a: f64 = 1.0;
    var b: f64 = 0.0;
    var c: f64 = 10.0;
    var d: f64 = 0.0;
    if (g(a, b, c, d) != 0.0) {
        libc.abort();
    }
    if (a != 1.0 || b != 0.0 || c != 10.0 || d != 0.0) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
