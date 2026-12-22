// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49644.c
// tags: portable c99 needs-libc
// c-note: _Complex double is represented as a struct pair (re, im); the
// c-note: complex multiplication *d * s is written componentwise with
// c-note: *d as a real operand. *c++ / *d++ are sequenced explicitly;
// c-note: pointer arithmetic is inside unsafe.
struct Cx_d { re: f64, im: f64 }
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var a: [12]Cx_d = [Cx_d { re: 0.0, im: 0.0 }, ..];
    var b: [12]f64 = [1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0, 11.0, 12.0];
    var s: Cx_d = Cx_d { re: 3.0, im: 1.0 };
    var c: ptr Cx_d = (&a[0]) as ptr Cx_d;
    var d: ptr f64 = (&b[0]) as ptr f64;
    for (var i: i32 = 0; i < 6; i += 1) {
        unsafe {
            var dv: f64 = *d;
            *c = Cx_d { re: dv * s.re - 0.0 * s.im, im: dv * s.im + 0.0 * s.re };
            c = c + 1;
            d = d + 1;
        }
    }
    var cend: ptr Cx_d = null;
    var dend: ptr f64 = null;
    unsafe {
        cend = (&a[0]) as ptr Cx_d + 6;
        dend = (&b[0]) as ptr f64 + 6;
    }
    if (c != cend || d != dend) {
        abort();
    }
    return 0;
}
