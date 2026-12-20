// source: refs/c-testsuite/tests/single-exec/00062.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the #ifdef branches are resolved by hand: FOO is defined to 1, so
// the inner #ifdef FOO keeps int x = 0 and main returns x
var x: i32 = 0;
fn main() -> i32 { unsafe {
    return x;
} }
