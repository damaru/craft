// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021212-1.c
// tags: portable c89
// c-note: the for loops are written as while loops; the uninitialised
// c-note: i and j are zero-initialised; indexing f is inside unsafe.
fn foo(m: i32, n: i32, f: ptr f64) -> void {
    var i: i32 = 0;
    var j: i32 = 0;
    var k: i32 = 1;
    j = 0;
    while (j < n) {
        i = k;
        while (i < m) {
            unsafe {
                f[i] = (i * j) as f64;
                f[i + j] = ((i + 1) * j) as f64;
            }
            i += 1;
        }
        j += 1;
    }
}
