// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/float-floor.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the __SIZEOF_DOUBLE__ == 8 branch is taken; d is computed in
// c-note: main instead of as a file-scope initializer. floor comes from
// c-note: cinclude math.h; floorf is declared in an extern "C" block.
use mlib = cinclude("math.h");
extern "C" {
    fn abort() -> void;
    fn floorf(x: f32) -> f32;
}
fn main() -> i32 {
    var d: f64 = 1024.0 - 1.0 / 32768.0;
    var df: f64 = mlib.floor(d);
    var f1: f32 = mlib.floor(d) as f32;
    if ((df as i32) != 1023 || (f1 as i32) != 1023) {
        abort();
    }
    return 0;
}
