// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/20030331-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static local const TWO23 lifted to an item const; __builtin_fabs
// c-note: rewritten as a manual f32 absolute value (compared in f64);
// c-note: global x reads/writes are inside unsafe.
const TWO23: f32 = 8388608.0;
var x: f32 = -1.5;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn rintf() -> f32 {
    unsafe {
        var ax: f32 = x;
        if (ax < (0.0 as f32)) {
            ax = -ax;
        }
        if ((ax as f64) < (TWO23 as f64)) {
            if (x > (0.0 as f32)) {
                x += TWO23;
                x -= TWO23;
            } else if (x < (0.0 as f32)) {
                x = TWO23 - x;
                x = -(x - TWO23);
            }
        }
        return x;
    }
}
fn main() -> i32 {
    var r: f32 = rintf();
    var expected: f32 = -2.0;
    if (r != expected) {
        abort();
    }
    exit(0);
    return 0;
}
