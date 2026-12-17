// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070605-1.c
// tags: portable c89
// c-note: errorptr is a var parameter because the loop steps it;
// c-note: pointer arithmetic and the store are inside unsafe.
fn quantize_fs_dither(width: c_uint, var errorptr: ptr c_short, dir: i32) -> void {
    var bpreverr: c_short = 0;
    for (var col: c_uint = width; col > 0; col -= 1) {
        unsafe {
            errorptr = errorptr + dir;
        }
    }
    unsafe {
        errorptr[0 as usize] = bpreverr;
    }
}
