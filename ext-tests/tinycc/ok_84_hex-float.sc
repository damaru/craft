// source: refs/tinycc/tests/tests2/84_hex-float.c
// tags: portable c89 needs-libc needs-cpp
// run: n+1 = 15
// c-note: 0xe is a hex integer literal (14), not a hex float; the array
// c-note: length macro NUM_NS_TYPES folds to 31. C main falls off the
// c-note: end; SafeC main returns 0 explicitly.
use io = cinclude("stdio.h");

var arr_g: [31]i32 = [0, ..];
fn main() -> i32 {
    io.printf("n+1 = %d\n", 0xe + 1);
    return 0;
}
