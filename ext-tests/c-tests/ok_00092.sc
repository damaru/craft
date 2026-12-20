// source: refs/c-testsuite/tests/single-exec/00092.c
// tags: portable c99
// review: ok
// c-note: the designated initialiser [2] = 2 leaves a[1] zero; the array has
// four elements, so sizeof is 4 * sizeof(i32)
var a: [4]i32 = [5, 0, 2, 3];
fn main() -> i32 { unsafe {
    if (sizeof([4]i32) != 4 * sizeof(i32)) { return 1; }
    if (a[0] != 5) { return 2; }
    if (a[1] != 0) { return 3; }
    if (a[2] != 2) { return 4; }
    if (a[3] != 3) { return 5; }
    return 0;
} }
