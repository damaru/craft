// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-8.c
// tags: portable c89
// c-note: PR77283 dg comment dropped. Pointer indexing is
// c-note: sequenced through locals inside unsafe.
fn foo(x: ptr f64, a: ptr f64, b: ptr f64, n: c_long, limit: f64) -> void {
    for (var i: c_long = 0; i < n; i += 1) {
        var cond: bool = false;
        var bv: f64 = 0.0;
        unsafe {
            cond = (a[i as usize] < limit);
            bv = b[i as usize];
        }
        if (cond) {
            unsafe {
                x[i as usize] = bv;
            }
        }
    }
}