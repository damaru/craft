// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40233.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((aligned(64))) on the typedef becomes
// c-note: pragma(align(64)) on struct Frame; the member is a plain
// c-note: i32. The pointer to the member is formed inside unsafe.
pragma(align(64))
struct Frame {
    i: i32
}
fn foo(p: ptr Frame) -> void {
    unsafe {
        var q: ptr i32 = (&(*p).i) as ptr i32;
        *q = 0;
    }
}
