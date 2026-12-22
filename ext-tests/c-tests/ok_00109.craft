// source: refs/c-testsuite/tests/single-exec/00109.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: i32 = 0;
    var y: i32 = 1;
    if (if x != 0 { 1 } else { 0 } != 0) { return 1; }
    if (if y != 0 { 0 } else { 1 } != 0) { return 2; }
    return 0;
}
