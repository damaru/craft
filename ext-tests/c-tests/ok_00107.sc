// source: refs/c-testsuite/tests/single-exec/00107.c
// tags: portable c89
// review: ok
type myint = i32;
var x: myint = 1;
fn main() -> i32 { unsafe {
    return x - 1;
} }
