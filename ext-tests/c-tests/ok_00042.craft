// source: refs/c-testsuite/tests/single-exec/00042.c
// tags: portable c89
// review: ok
// c-note: the anonymous union is named U_00042 at item level
union U_00042 { a: i32, b: i32 }
fn main() -> i32 { unsafe {
    var u: U_00042 = U_00042 { a: 0 };
    u.a = 1;
    u.b = 3;
    if (u.a != 3 || u.b != 3) { return 1; }
    return 0;
} }
