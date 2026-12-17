// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011023-1.c
// tags: portable c89 gcc-ext
// c-note: the nested baz is lifted to a top-level baz_fn defined before
// c-note: bar (SafeC has no nested functions). The forward declaration
// c-note: of bar is dropped in favor of the definition. The
// c-note: uninitialised tmp is zero-initialised.
extern "C" {
    fn foo(x: ptr c_char) -> void;
}
fn baz_fn() -> void {
    var tmp: [2]c_char = [0, 0];
    foo((&tmp[0]) as ptr c_char);
}
fn bar() -> void {
    baz_fn();
}
