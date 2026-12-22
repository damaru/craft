// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110444-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_pow(x, 2) with constant exponent 2 is rewritten as
// c-note: x * x. Pointer indexing is inside unsafe.
fn f(a: ptr f32, b: ptr f32, c: ptr f32, size: i32) -> void {
    var t0: f32 = 0.0;
    var t1: f32 = 0.0;
    unsafe {
        t0 = b[0] - c[0] * c[0];
        t1 = b[1] - c[1] * c[1];
        a[0] = t0;
        a[1] = t1;
    }
}
