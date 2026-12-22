// source: refs/c-testsuite/tests/single-exec/00024.c
// tags: portable c89
// review: ok
struct s { x: i32, y: i32 }
type S_00024 = s;
var v: S_00024 = S_00024 { x: 0, y: 0 };
fn main() -> i32 { unsafe {
    v.x = 1;
    v.y = 2;
    return 3 - v.x - v.y;
} }
