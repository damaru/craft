// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030310-1.c
// tags: portable c89
// c-note: static inline becomes a plain fn; the uninitialised locals
// c-note: are zero-initialised.
fn foo(accept: c_char) -> void {
    var s: c_char = 0;
    while (s == accept) {
    }
}
fn bar() -> void {
    var ch: c_char = 0;
    foo(ch);
}
