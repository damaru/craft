// source: refs/c-testsuite/tests/single-exec/00009.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: i32 = 0;
    x = 1;
    x = x * 10;
    x = x / 2;
    x = x % 3;
    return x - 2;
}
