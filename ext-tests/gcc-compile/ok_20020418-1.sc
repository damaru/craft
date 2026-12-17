// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020418-1.c
// tags: portable c89 needs-libc
// c-note: the bare return in foo and the fall-off-the-end in bar become
// c-note: return 0.0, since SafeC requires a value on every path.
extern "C" {
    fn baz() -> void;
}
fn foo() -> f64 {
    baz();
    return 0.0;
}
fn bar() -> f64 {
    baz();
    return 0.0;
}
