// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021120-2.c
// tags: portable c89 gcc-ext
// c-note: the duplicate extern inline bar definition is dropped and the
// c-note: static bar (which calls foo) is kept once; extern inline
// c-note: becomes a plain fn.
fn foo() -> i32 {
    return 0;
}
fn bar() -> i32 {
    return foo();
}
