// source: refs/c-testsuite/tests/single-exec/00047.c
// tags: portable c89
// review: ok
struct S_00047 { a: i32, b: i32, c: i32 }
var s: S_00047 = S_00047 { a: 1, b: 2, c: 3 };
fn main() -> i32 { unsafe {
    if (s.a != 1) { return 1; }
    if (s.b != 2) { return 2; }
    if (s.c != 3) { return 3; }
    return 0;
} }
