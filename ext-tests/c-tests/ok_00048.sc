// source: refs/c-testsuite/tests/single-exec/00048.c
// tags: portable c99
// review: ok
struct S { a: i32, b: i32 }
var s: S = S { b: 2, a: 1 };
fn main() -> i32 { unsafe {
    if (s.a != 1) { return 1; }
    if (s.b != 2) { return 2; }
    return 0;
} }
