// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020411-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __complex__ float is represented as CF { re, im }; __real__ and
// c-note: __imag__ become field accesses and __builtin_conjf negates im.
use libc = cinclude("stdlib.h");
struct CF { re: f32, im: f32 }
fn foo() -> CF {
    var f: [1]CF = [CF { re: 0.0, im: 0.0 }];
    f[0].re = 1.0;
    f[0].im = 1.0;
    f[0].im = 0.0 - f[0].im;
    return f[0];
}
fn main() -> i32 {
    var d: [1]CF = [CF { re: 0.0, im: 0.0 }];
    d[0] = foo();
    if (d[0].re != 1.0 || d[0].im != 0.0 - 1.0) {
        libc.abort();
    }
    libc.exit(0);
    return 0;
}
