// source: refs/c-testsuite/tests/single-exec/00050.c
// tags: portable c11
// review: ok
struct S1 { a: i32, b: i32 }
union U_00050 { c: i32, d: i32 }
struct S2 { a: i32, b: i32, u: U_00050, s: S1 }
var v: S2 = S2 { a: 1, b: 2, u: U_00050 { c: 3 }, s: S1 { a: 4, b: 5 } };
fn main() -> i32 { unsafe {
    if (v.a != 1) { return 1; }
    if (v.b != 2) { return 2; }
    if (v.u.c != 3 || v.u.d != 3) { return 3; }
    if (v.s.a != 4) { return 4; }
    if (v.s.b != 5) { return 5; }
    return 0;
} }
