// source: refs/c-testsuite/tests/single-exec/00006.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: i32 = 0;
    x = 50;
    while (x != 0) { x = x - 1; }
    return x;
}
