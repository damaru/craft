// source: refs/c-testsuite/tests/single-exec/00054.c
// tags: portable c89
// review: ok
enum E { x, y, z }
fn main() -> i32 {
    var e: E = E.x;
    if (E.x as i32 != 0) { return 1; }
    if (E.y as i32 != 1) { return 2; }
    if (E.z as i32 != 2) { return 3; }
    e = E.x;
    return e as i32;
}
