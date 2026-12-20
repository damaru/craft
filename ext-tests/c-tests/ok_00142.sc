// source: refs/c-testsuite/tests/single-exec/00142.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: neither FOO nor BAR is defined, so the third branch (int c) is
// the one kept
var c: i32 = 0;
fn main() -> i32 { unsafe {
    return c;
} }