// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030206-1.c
// tags: portable c89 needs-libc
// c-note: the fall-off-the-end of baz becomes return 0.0.
extern "C" {
    fn foo(d: f32) -> void;
    fn bar(d: f32) -> f32;
}
fn baz(d: f32) -> f32 {
    foo(bar(d));
    return 0.0;
}
