// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr27341-2.c
// tags: portable c99 gcc-ext
// c-note: _Complex double *dest becomes ptr cx_double; dest[1]
// c-note: += 1 adds to the real part only. The -fpermissive dg
// c-note: option is dropped (no SafeC equivalent needed here).
struct cx_double {
    re: f64,
    im: f64
}
extern "C" {
    fn zgemm_(a: ptr const f64, b: ptr const i32) -> void;
}
fn matmul_c8(dest: ptr cx_double) -> void {
    const ldc: i32 = 0;
    const zero: f64 = 0.0;
    zgemm_((&zero) as ptr const f64, (&ldc) as ptr const i32);
    unsafe {
        var p: ptr cx_double = dest + (1 as usize);
        (*p).re = (*p).re + 1.0;
    }
}
