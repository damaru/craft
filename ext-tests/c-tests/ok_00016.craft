// source: refs/c-testsuite/tests/single-exec/00016.c
// tags: portable c89
// review: ok
fn main() -> i32 { unsafe {
    var arr: [2]i32 = [0, 0];
    var p: ptr i32 = null;
    p = raw_ptr(arr) + 1;
    *p = 0;
    return arr[1];
} }
