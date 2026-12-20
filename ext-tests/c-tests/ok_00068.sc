// source: refs/c-testsuite/tests/single-exec/00068.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: #elif 1 keeps int x = 0
var x: i32 = 0;
fn main() -> i32 { unsafe {
    return x;
} }
