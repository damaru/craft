// source: refs/c-testsuite/tests/single-exec/00073.c
// tags: portable c89
// review: ok
fn main() -> i32 { unsafe {
    var arr: [2]i32 = [0, 0];
    var p: ptr i32 = null;
    p = raw_ptr(arr) + 1;
    p = p - 1;
    *p = 123;
    if (arr[0] != 123) { return 1; }
    return 0;
} }
