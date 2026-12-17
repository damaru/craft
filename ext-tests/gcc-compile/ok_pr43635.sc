// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43635.c
// tags: portable c89 gcc-ext
// c-note: the dg option -fpermissive is the point of the test: d is
// c-note: declared void(void) but cast through a pointer to a function
// c-note: returning void(float). That cast is spelled directly in the
// c-note: extern declaration; the x indirection and (*x)() call are kept
// c-note: in shape inside unsafe.
extern "C" {
    fn d() -> (f32) -> void;
}
fn foo() -> (f32) -> void {
    var x: ptr (() -> (f32) -> void) = (&d) as ptr (() -> (f32) -> void);
    unsafe {
        return (*x)();
    }
}
