// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr84425.c
// tags: portable c89 gcc-ext
// c-note: the optimize(0) attribute on bar is dropped (no SafeC
// c-note: equivalent; pragmas do not change semantics). Definitions are
// c-note: ordered bar before foo; foo is called before its definition,
// c-note: which checks without a prototype.
fn bar(x: i32) -> void {
    if (x > 10) {
        foo(x);
    }
}
fn foo(x: i32) -> void {
    if (x < 5) {
        bar(x);
    }
}
