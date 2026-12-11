// source: refs/c-testsuite/tests/single-exec/00100.c
// tags: portable c89
// review: ok
fn foo() -> i32 {
    return 0;
}
fn main() -> i32 {
    return foo();
}
