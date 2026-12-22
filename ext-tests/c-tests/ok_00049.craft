// source: refs/c-testsuite/tests/single-exec/00049.c
// tags: portable c99
// review: ok
var x: i32 = 10;
struct S { a: i32, p: ptr i32 }
var s: S = unsafe { S { p: (&x) as ptr i32, a: 1 } };
fn main() -> i32 { unsafe {
    if (s.a != 1) { return 1; }
    if (*s.p != 10) { return 2; }
    return 0;
} }
