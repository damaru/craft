// source: refs/c-testsuite/tests/single-exec/00067.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: #if 1 keeps int x = 0; the #if 0 branch is dropped
var x: i32 = 0;
fn main() -> i32 { unsafe {
    return x;
} }
