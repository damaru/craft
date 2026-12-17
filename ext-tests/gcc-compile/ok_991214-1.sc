// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991214-1.c
// tags: portable c89
// c-note: the array parameter decays to ptr f64; all indexing and
// c-note: dereferences are inside unsafe.
fn foo(bar: ptr f64, zp: ptr f64, n: i32) -> void {
    var i: i32 = 0;
    for (var j: i32 = 0; j < n; j += 1) {
        i += j + 1;
        var zv: f64 = 0.0;
        unsafe {
            zv = *zp;
            bar[i as usize] = bar[i as usize] * (1.0 + zv);
        }
    }
}
