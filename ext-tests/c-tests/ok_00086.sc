// source: refs/c-testsuite/tests/single-exec/00086.c
// tags: portable c89
// review: ok
fn main() -> i32 {
    var x: c_short = 0;
    x = 0;
    x = (x + 1) as c_short;
    if (x != 1) { return 1; }
    return 0;
}
