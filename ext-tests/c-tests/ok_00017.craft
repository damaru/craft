// source: refs/c-testsuite/tests/single-exec/00017.c
// tags: portable c89
// review: ok
// c-note: the anonymous struct is named S_00017 at item level
struct S_00017 { x: i32, y: i32 }
fn main() -> i32 {
    var s: S_00017 = S_00017 { x: 0, y: 0 };
    s.x = 3;
    s.y = 5;
    return s.y - s.x - 2;
}
