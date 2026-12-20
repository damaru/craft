// source: refs/c-testsuite/tests/single-exec/00005.c
// tags: portable c89
// review: ok
fn main() -> i32 { unsafe {
    var x: i32 = 0;
    var p: ptr i32 = null;
    var pp: ptr (ptr i32) = null;
    x = 0;
    p = (&x) as ptr i32;
    pp = (&p) as ptr (ptr i32);
    if (*p != 0) { return 1; }
    if (**pp != 0) { return 1; } else { **pp = 1; }
    if (x != 0) { return 0; } else { return 1; }
} }
