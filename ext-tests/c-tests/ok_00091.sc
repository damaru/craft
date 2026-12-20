// source: refs/c-testsuite/tests/single-exec/00091.c
// tags: portable c89
// review: ok
struct S_00091 { v: i32, sub: [2]i32 }
var a: [1]S_00091 = [S_00091 { v: 1, sub: [2, 3] }];
fn main() -> i32 { unsafe {
    if (a[0].v != 1) { return 1; }
    if (a[0].sub[0] != 2) { return 2; }
    if (a[0].sub[1] != 3) { return 3; }
    return 0;
} }
