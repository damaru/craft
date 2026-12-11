// source: refs/c-testsuite/tests/single-exec/00065.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the function-like macro ADD(X, Y) becomes a plain fn
fn ADD(x: i32, y: i32) -> i32 {
    return x + y;
}
fn main() -> i32 {
    return ADD(1, 2) - 3;
}
