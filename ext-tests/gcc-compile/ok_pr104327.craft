// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr104327.c
// tags: portable c89 gcc-ext
// c-note: the always_inline/cold/optimize attributes are dropped;
// c-note: the void foo(int *) prototype becomes an extern "C"
// c-note: declaration.
extern "C" {
    fn foo(x: ptr i32) -> void;
}
fn bar(x: ptr i32) -> void {
    foo(x);
}
fn baz(x: ptr i32) -> void {
    bar(x);
}
