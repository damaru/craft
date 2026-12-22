// source: refs/c-testsuite/tests/single-exec/00035.c
// tags: portable c89
// review: ok
// c-note: C's ! on an int becomes == 0 / != 0; the C test compares the result
// to 0/1, which here is the bool itself
fn main() -> i32 {
    var x: i32 = 0;
    x = 4;
    if ((x == 0) != false) { return 1; }
    if ((x != 0) != true) { return 1; }
    if (-x != 0 - 4) { return 1; }
    return 0;
}
