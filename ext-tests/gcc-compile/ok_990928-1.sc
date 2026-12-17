// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990928-1.c
// tags: portable c89
// c-note: the unused pointers to incomplete types are dropped (the
// c-note: test only checks the function shape); inline is dropped.
fn foo() -> i32 {
    return 1;
}
