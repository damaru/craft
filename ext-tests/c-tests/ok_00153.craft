// source: refs/c-testsuite/tests/single-exec/00153.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the macros x and y() both rename to f, so s.x = 0 and s.y() are
// s.f = 0 and s.f; the anonymous struct is named S and the typedef is
// dropped
struct S { f: i32 }
fn main() -> i32 {
    var s: S = S { f: 0 };
    s.f = 0;
    return s.f;
}