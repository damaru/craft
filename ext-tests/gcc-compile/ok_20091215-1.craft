// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20091215-1.c
// tags: portable c89 gcc-ext
// c-note: the K&R definition of bar is normalized to typed parameters
// c-note: (ptr void, ptr c_char). foo passes y + 1 (a short) where bar
// c-note: expects a char pointer; the cast is sequenced in unsafe.
// c-note: baz is an extern "C" declaration.
extern "C" {
    fn baz(y: ptr c_char) -> void;
}
fn foo(x: ptr void, y: c_short) -> void {
    var yp: ptr c_char = null;
    unsafe {
        yp = ((y as i32) + 1) as ptr c_char;
    }
    bar(x, yp);
}
fn bar(x: ptr void, y: ptr c_char) -> void {
    baz(y);
}
