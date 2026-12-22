// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37742-3.c
// tags: portable c89 gcc-ext
// c-note: __restrict__ on the parameters is dropped. All pointer
// c-note: arithmetic, indexing and dereference are inside unsafe.
fn matmul_i4(dest_y: ptr i32, abase: ptr const i32, bbase_y: ptr const i32, count: i32, xcount: i32, ycount: i32, aystride: i32) -> void {
    for (var y: i32 = 0; y < ycount; y += 1) {
        for (var n: i32 = 0; n < count; n += 1) {
            var abase_n: ptr const i32 = null;
            var bbase_yn: i32 = 0;
            unsafe {
                abase_n = abase + ((n * aystride) as usize);
                bbase_yn = bbase_y[n as usize];
            }
            for (var x: i32 = 0; x < xcount; x += 1) {
                unsafe { dest_y[x as usize] = dest_y[x as usize] + (abase_n[x as usize] * bbase_yn); }
            }
        }
    }
}
