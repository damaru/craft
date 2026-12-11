// source: refs/c-testsuite/tests/single-exec/00102.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: i32 = 0;
    x = 1;
    if ((x << 1) != 2) { return 1; }
    return 0;
}
