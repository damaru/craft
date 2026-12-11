// source: refs/c-testsuite/tests/single-exec/00044.c
// tags: portable c89
// review: ok
// c-note: the inner block's struct T { int z; } shadows the outer one in C;
// SafeC has no block-scoped type, so the inner declaration is dropped
struct T { x: i32 }
fn main() -> i32 {
    var v: T = T { x: 0 };
    v.x = 2;
    if (v.x != 2) { return 1; }
    return 0;
}
