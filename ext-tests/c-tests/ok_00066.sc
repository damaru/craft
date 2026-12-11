// source: refs/c-testsuite/tests/single-exec/00066.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: FOO(X,Y,Z) becomes a plain fn; the SEMI macro is just a semicolon
const A: i32 = 3;
fn FOO(x: i32, y: i32, z: i32) -> i32 {
    return x + y + z;
}
fn main() -> i32 {
    if (FOO(1, 2, A) != 6) { return 1; }
    return FOO(0, 0, 0);
}
