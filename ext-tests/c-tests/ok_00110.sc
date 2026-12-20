// source: refs/c-testsuite/tests/single-exec/00110.c
// tags: portable c89
// review: ok
// c-note: extern int x plus int x; is one global definition
var x: i32 = 0;
fn main() -> i32 { unsafe {
    return x;
} }
