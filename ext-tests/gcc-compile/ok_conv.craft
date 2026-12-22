// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/conv.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes io.printf from cinclude stdio.h.
// c-note: unsigned int/int become c_uint/i32. ~0u and 1 << 31 are
// c-note: computed in c_uint locals before the calls. main falls off
// c-note: the end in C; return 0 added.
use io = cinclude("stdio.h");
fn u2d(u: c_uint) -> f64 {
    return u as f64;
}
fn i2d(i: i32) -> f64 {
    return i as f64;
}
fn d2u(d: f64) -> c_uint {
    return d as c_uint;
}
fn d2i(d: f64) -> i32 {
    return d as i32;
}
fn main() -> i32 {
    var mu: c_uint = (0 as c_uint) - (1 as c_uint);
    var hu: c_uint = (1 as c_uint) << (31 as c_uint);
    var ou: c_uint = 1;
    io.printf("%lf, %lf, %lf\n", u2d(mu), u2d(hu), u2d(ou));
    io.printf("%lf, %lf, %lf\n", i2d(0 - 1), i2d(0 - 2147483647 - 1), i2d(1));
    io.printf("%u, %u, %u\n", d2u(u2d(mu)), d2u(u2d(hu)), d2u(u2d(ou)));
    io.printf("%d, %d, %d\n", d2i(i2d(0 - 1)), d2i(i2d(0 - 2147483647 - 1)), d2i(i2d(1)));
    return 0;
}
