// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr43845.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((const)) on the function-pointer typedef is
// c-note: dropped. The pf->ssd() call reads the function pointer field
// c-note: inside unsafe, then calls it.
type x264_pixel_cmp_t = () -> i32;
struct x264_pixel_function_t {
    ssd: x264_pixel_cmp_t
}
fn x264_pixel_ssd_wxh(pf: ptr x264_pixel_function_t, i_width: i32) -> i32 {
    var i_ssd: i32 = 0;
    var x: i32 = 0;
    while (x < i_width) {
        var f: x264_pixel_cmp_t = null;
        unsafe {
            f = (*pf).ssd;
        }
        i_ssd += f();
        x += 1;
    }
    return i_ssd;
}
