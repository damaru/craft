// source: refs/c-testsuite/tests/single-exec/00090.c
// tags: portable c89
// review: ok
var a: [3]i32 = [0, 1, 2];
fn main() -> i32 { unsafe {
    if (a[0] != 0) { return 1; }
    if (a[1] != 1) { return 2; }
    if (a[2] != 2) { return 3; }
    return 0;
} }
