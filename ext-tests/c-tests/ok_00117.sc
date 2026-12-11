// source: refs/c-testsuite/tests/single-exec/00117.c
// tags: portable c89
fn main() -> i32 {
    var x: [2]i32 = [1, 0];
    return x[1];
}
