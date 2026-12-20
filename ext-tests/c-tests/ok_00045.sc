// source: refs/c-testsuite/tests/single-exec/00045.c
// tags: portable c89
// review: fixed restored the file-scope pointer initialiser p = &x (was assigned in main)
var x: i32 = 5;
var y: c_long = 6;
var p: ptr i32 = unsafe { (&x) as ptr i32 };
fn main() -> i32 { unsafe {
    if (x != 5) { return 1; }
    if (y != 6) { return 2; }
    if (*p != 5) { return 3; }
    return 0;
} }
