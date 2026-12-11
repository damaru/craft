// source: refs/c-testsuite/tests/single-exec/00007.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: i32 = 0;
    x = 1;
    for (x = 10; x != 0; x = x - 1) { }
    if (x != 0) { return 1; }
    x = 10;
    for (; x != 0;) { x = x - 1; }
    return x;
}
