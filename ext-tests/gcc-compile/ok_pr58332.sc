// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58332.c
// tags: portable c89 gcc-ext
// c-note: static/inline on foo and the __optimize__(0) attribute
// c-note: on bar are dropped.
fn foo(x: i32) -> i32 {
    return x + 1;
}
fn bar() -> i32 {
    return foo(100);
}
