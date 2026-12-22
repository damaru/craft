// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980709-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: volatile on a is dropped; pow comes from cinclude math.h and
// c-note: is called in unsafe.
use mlib = cinclude("math.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: f64 = 32.0;
    var c: f64 = 0.0;
    unsafe {
        c = mlib.pow(a, 1.0 / 3.0);
    }
    if (c + 0.1 > 3.174802 && c - 0.1 < 3.174802) {
        exit(0);
    } else {
        abort();
    }
    return 0;
}
