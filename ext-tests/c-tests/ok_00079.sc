// source: refs/c-testsuite/tests/single-exec/00079.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the macro x(y) becomes a plain fn; the local var x shadows the fn
// name in C, so the fn is renamed xf here
fn xf(y: i32) -> i32 {
    return y + 1;
}
fn main() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    y = 0;
    x = xf(y);
    if (x != 1) { return 1; }
    return 0;
}
