// source: refs/c-testsuite/tests/single-exec/00106.c
// tags: portable c89
// review: ok
struct S1 { x: i32 }
struct S2 { s1: S1 }
fn main() -> i32 {
    var s2: S2 = S2 { s1: S1 { x: 0 } };
    s2.s1.x = 1;
    return 0;
}
