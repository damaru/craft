// source: refs/c-testsuite/tests/single-exec/00063.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: BAR is 0 so #ifdef BAR is false; FOO gets defined and the inner
// #ifdef FOO keeps int x = BAR; main returns BAR
const BAR: i32 = 0;
var x: i32 = BAR;
fn main() -> i32 {
    return BAR;
}
