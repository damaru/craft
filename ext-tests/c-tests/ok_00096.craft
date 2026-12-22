// source: refs/c-testsuite/tests/single-exec/00096.c
// tags: portable c89
// review: ok
// c-note: the three x declarations collapse to one global initialised to 3
var x: i32 = 3;
fn main() -> i32 { unsafe {
    if (x != 3) { return 0; }
    x = 0;
    return x;
} }
