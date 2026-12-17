// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030604-1.c
// tags: portable c89
// c-note: the uninitialised locals are zero-initialised (butterfly,
// c-note: T1re, T2re) and Z to null; Z[offset] is read in unsafe.
fn f() -> void {
    var butterfly: c_uint = 0;
    var zptr: ptr f64 = null;
    for (var block: c_uint = 0; block < 512; block += 512) {
        var offset: c_uint = 0;
        var t1re: f64 = 0.0;
        var t2re: f64 = 0.0;
        offset = butterfly + block;
        t1re = t1re + t2re;
        unsafe {
            t2re = zptr[offset] + t1re;
        }
    }
}
