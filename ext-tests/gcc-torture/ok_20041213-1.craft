// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20041213-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the __AVR__ sqrtf asm-name branch is dropped (non-AVR target);
// c-note: sqrt comes from math.h via cinclude. once++ is sequenced
// c-note: explicitly; 0.0 / 0.0 is computed from a runtime zero. The
// c-note: once and x globals are accessed inside unsafe.
use mlib = cinclude("math.h");
extern "C" {
    fn abort() -> void;
}
var once: i32 = 0;
var xg: f64 = 0.0;
fn foo() -> f64 {
    var old: i32 = 0;
    unsafe {
        old = once;
        once += 1;
        if (old != 0) {
            abort();
        }
        var z: f64 = 0.0;
        return z / z;
    }
}
fn main() -> i32 {
    unsafe {
        xg = mlib.sqrt(foo());
    }
    return 0;
}
