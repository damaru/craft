// source: refs/c-testsuite/tests/single-exec/00071.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: X is defined then #undef'd, so #ifdef X is false and FAIL is dropped
fn main() -> i32 {
    return 0;
}
