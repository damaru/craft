// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/builtin_unreachable-1.c
// tags: portable c89 gcc-ext
// c-note: the bodiless bar prototype becomes an extern "C" declaration.
// c-note: __builtin_unreachable() after the call is dropped; the void
// c-note: function simply falls off its end.
extern "C" {
    fn bar(s: ptr const c_char) -> void;
}
fn foo() -> void {
    bar("foo");
}
