// source: refs/c-testsuite/tests/single-exec/00094.c
// tags: portable c89
// review: ok
// c-note: extern int x is a declaration without definition; SafeC has no
// extern var, so x is declared as a global with a zero value
var x: i32 = 0;
fn main() -> i32 {
    return 0;
}
