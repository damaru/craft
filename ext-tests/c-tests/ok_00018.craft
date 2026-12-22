// source: refs/c-testsuite/tests/single-exec/00018.c
// tags: portable c89
// review: ok
struct S { x: i32, y: i32 }
fn main() -> i32 { unsafe {
    var s: S = S { x: 0, y: 0 };
    var p: ptr S = null;
    p = (&s) as ptr S;
    s.x = 1;
    (*p).y = 2;
    return (*p).y + (*p).x - 3;
} }
