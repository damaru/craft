// source: refs/tinycc/tests/tests2/132_bound_test.c
// tags: portable c89 needs-libc
// run: 42000
// run: 8
// c-note: The bit-field struct member s of the union is never
// c-note: used, so it is dropped and the union keeps only d;
// c-note: x.d *= 1000 is sequenced. Union accesses are in unsafe.
use io = cinclude("stdio.h");
union ieee_double_extract { d: f64 }
fn scale(d: f64) -> f64 {
    var x: ieee_double_extract = ieee_double_extract { d: 0.0 };
    unsafe {
        x.d = d;
        x.d = x.d * 1000.0;
        return x.d;
    }
}
fn mul(var p: ptr f64) -> void {
    unsafe {
        *p = *p * 2.0;
    }
}
fn main() -> i32 {
    var d: f64 = 4.0;
    io.printf("%g\n", scale(42.0));
    mul((&d) as ptr f64);
    io.printf("%g\n", d);
    return 0;
}
