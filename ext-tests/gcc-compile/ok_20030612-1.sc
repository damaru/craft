// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030612-1.c
// tags: portable c89
// c-note: the dg gnu89 option is dropped; test is renamed test_fn
// c-note: (reserved word); the implicitly declared bar becomes an
// c-note: extern "C" fn.
extern "C" {
    fn bar(x: i32) -> void;
}
fn foo(v0: c_longlong, v1: c_longlong) -> void {
    bar((v0 == v1) as i32);
}
fn test_fn() -> void {
    foo(0, 1);
}
