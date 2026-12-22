// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020715-1.c
// tags: portable c89 needs-libc
// c-note: the unspecified-parameter prototypes normalise to f(c_char)
// c-note: and g(); the uninitialised locals are zero-initialised.
extern "C" {
    fn f(c: c_char) -> void;
    fn g() -> void;
}
fn scale() -> void {
    var width: i32 = 0;
    var bytes: c_char = 0;
    var src: ptr c_char = null;
    if (width != 0) {
        unsafe {
            bytes = *src;
        }
        g();
        width = width * (bytes as i32);
    }
    f(bytes);
}
