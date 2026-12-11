// source: refs/c-testsuite/tests/single-exec/00028.c
// tags: portable c89
fn main() -> i32 {
    var x: i32 = 0;
    x = 1;
    x = x & 3;
    return x - 1;
}
