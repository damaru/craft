// source: refs/c-testsuite/tests/single-exec/00070.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: DEF is not yet defined at the first #ifndef, so int x = 0 is kept
var x: i32 = 0;
fn main() -> i32 { unsafe {
    return x;
} }
