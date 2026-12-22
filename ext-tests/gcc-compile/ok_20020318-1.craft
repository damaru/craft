// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020318-1.c
// tags: portable c89
// c-note: the K&R parameter declaration char c is normalised to a
// c-note: typed parameter; the (void) &c statement is dropped. bar is
// c-note: an extern "C" declaration; its int result is cast to c_char.
extern "C" {
    fn bar() -> i32;
}
fn foo(c: c_char) -> void {
}
fn baz() -> void {
    foo(bar() as c_char);
}
