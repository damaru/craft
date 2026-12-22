// source: refs/c-testsuite/tests/single-exec/00147.c
// tags: portable c99
// review: ok
// c-note: the designated initialisers are listed in index order, which is
// the same array
var arr: [3]i32 = [0, 1, 2];
fn main() -> i32 { unsafe {
    if (arr[0] != 0) {
        return 1;
    }
    if (arr[1] != 1) {
        return 2;
    }
    if (arr[2] != 2) {
        return 3;
    }
    return 0;
} }