// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23944.c
// tags: portable c89
// c-note: float src[][4] is spelled ptr [4]f32; *(src[3]) is the
// c-note: first element of row 3, via pointer arithmetic in unsafe.
fn f(src: ptr [4]f32) -> f32 {
    unsafe {
        var rowp: ptr [4]f32 = src + (3 as usize);
        var row: [4]f32 = *rowp;
        return row[0];
    }
}
