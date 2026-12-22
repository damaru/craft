// source: refs/c-testsuite/tests/single-exec/00031.c
// tags: portable c89
// review: ok
// c-note: ++x/--x and x++/x-- are split into the two steps they denote
fn zero() -> i32 {
    return 0;
}
fn one() -> i32 {
    return 1;
}
fn main() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    x = zero();
    x += 1;
    y = x;
    if (x != 1) { return 1; }
    if (y != 1) { return 1; }
    x = one();
    x -= 1;
    y = x;
    if (x != 0) { return 1; }
    if (y != 0) { return 1; }
    x = zero();
    y = x;
    x += 1;
    if (x != 1) { return 1; }
    if (y != 0) { return 1; }
    x = one();
    y = x;
    x -= 1;
    if (x != 0) { return 1; }
    if (y != 1) { return 1; }
    return 0;
}
