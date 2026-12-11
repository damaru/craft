// source: refs/c-testsuite/tests/single-exec/00145.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the three #if conditions fold by hand: 0 && (0/0) is 0
// (short-circuit, the division never runs), -1 || (0/0) is 1, and
// -1 ? 3 : (0/0) is 3, so 0 != 0, 1 != 1 and 3 != 3 are all false and no
// #error fires
fn main() -> i32 {
    return 0;
}