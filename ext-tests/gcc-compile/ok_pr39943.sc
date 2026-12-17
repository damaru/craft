// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39943.c
// tags: portable c89
// c-note: the index array parameter is spelled ptr c_uint; indexing
// c-note: it is inside unsafe. 1.0F is the f32 literal 1.0.
fn gl_fog_index_pixels(f: f32, n: c_uint, index: ptr c_uint) -> void {
    for (var i: c_uint = 0; i < n; i += 1) {
        unsafe {
            index[i as usize] = (((index[i as usize]) as f32) + (1.0 - f)) as c_uint;
        }
    }
}
