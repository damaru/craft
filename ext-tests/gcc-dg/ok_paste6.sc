// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste6.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-ftrack-macro-expansion=0); bar(x)=foo(x) and
// c-note: baz(x)=bar(##x) hand-resolved: baz(y) intends foo(y), written
// c-note: out directly. The ## at the start of the replacement list is
// c-note: a dg-error (no valid preprocessing token to paste) and has no
// c-note: SafeC form, so the pasted expansion is written without it.
// c-note: main added (compile-only C file, no main).
extern "C" {
    fn foo(x: c_int) -> c_int;
}
fn quux(y: c_int) -> c_int {
    return foo(y);
}
fn main() -> i32 {
    return 0;
}
