// source: refs/c-testsuite/tests/single-exec/00004.c
// tags: portable c89
// review: ok
fn main() -> i32 { unsafe {
    var x: i32 = 0;
    var p: ptr i32 = null;
    x = 4;
    p = (&x) as ptr i32;
    *p = 0;
    return *p;
} }
