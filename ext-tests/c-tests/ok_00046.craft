// source: refs/c-testsuite/tests/single-exec/00046.c
// tags: portable c11
// review: ok
// c-note: the anonymous union and nested anonymous structs are named
// U_00046 / NestA_00046 / NestB_00046 / NestC_00046; C's anonymous-member
// access (v.b1, v.c, v.d) goes through the named members
struct NestC_00046 { d: i32 }
struct NestB_00046 { c: i32 }
union U_00046 { b1: i32, b2: i32 }
struct NestA_00046 { u: U_00046 }
struct s { a: i32, na: NestA_00046, nb: NestB_00046, nc: NestC_00046 }
fn main() -> i32 { unsafe {
    var v: s = s { a: 0, na: NestA_00046 { u: U_00046 { b1: 0 } }, nb: NestB_00046 { c: 0 }, nc: NestC_00046 { d: 0 } };
    v.a = 1;
    v.na.u.b1 = 2;
    v.nb.c = 3;
    v.nc.d = 4;
    if (v.a != 1) { return 1; }
    if (v.na.u.b1 != 2 && v.na.u.b2 != 2) { return 2; }
    if (v.nb.c != 3) { return 3; }
    if (v.nc.d != 4) { return 4; }
    return 0;
} }
