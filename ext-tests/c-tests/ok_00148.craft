// source: refs/c-testsuite/tests/single-exec/00148.c
// tags: portable c99
// review: ok
// c-note: the designated struct initialisers are listed in index order
struct S { a: i32, b: i32 }
var arr: [2]S = [S { a: 1, b: 2 }, S { a: 3, b: 4 }];
fn main() -> i32 { unsafe {
    if (arr[0].a != 1) {
        return 1;
    }
    if (arr[0].b != 2) {
        return 2;
    }
    if (arr[1].a != 3) {
        return 3;
    }
    if (arr[1].b != 4) {
        return 4;
    }
    return 0;
} }