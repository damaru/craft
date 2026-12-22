// source: refs/c-testsuite/tests/single-exec/00039.c
// tags: portable c89
// review: ok
fn main() -> i32 { unsafe {
    var p: ptr void = null;
    var x: i32 = 0;
    x = 2;
    p = (&x) as ptr void;
    if (*(p as ptr i32) != 2) { return 1; }
    return 0;
} }
