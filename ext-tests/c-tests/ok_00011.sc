// source: refs/c-testsuite/tests/single-exec/00011.c
// tags: portable c89
// review: ok
// c-note: chained assignment x = y = 0 split into two statements
fn main() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x = y;
    y = 0;
    return x;
}
