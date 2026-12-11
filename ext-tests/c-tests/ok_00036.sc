// source: refs/c-testsuite/tests/single-exec/00036.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: i32 = 0;
    x = 0;
    x += 2;
    x += 2;
    if (x != 4) { return 1; }
    x -= 1;
    if (x != 3) { return 2; }
    x *= 2;
    if (x != 6) { return 3; }
    return 0;
}
