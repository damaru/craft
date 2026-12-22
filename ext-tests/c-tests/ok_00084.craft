// source: refs/c-testsuite/tests/single-exec/00084.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: ARGS(...) becomes the plain argument list
fn none() -> i32 {
    return 0;
}
fn one(a: i32) -> i32 {
    if (a != 1) { return 1; }
    return 0;
}
fn two(a: i32, b: i32) -> i32 {
    if (a != 1) { return 1; }
    if (b != 2) { return 1; }
    return 0;
}
fn three(a: i32, b: i32, c: i32) -> i32 {
    if (a != 1) { return 1; }
    if (b != 2) { return 1; }
    if (c != 3) { return 1; }
    return 0;
}
fn main() -> i32 {
    if (none() != 0) { return 1; }
    if (one(1) != 0) { return 2; }
    if (two(1, 2) != 0) { return 3; }
    if (three(1, 2, 3) != 0) { return 4; }
    return 0;
}
