// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr54552-1.c
// tags: portable c89
// c-note: the VLA typedef double T[n] is concretised to the size
// c-note: actually used: n = 10, so sizeof(T) is 80 bytes. The
// c-note: cast compound-literal statement (no effect) becomes a
// c-note: local [80]c_uchar array viewed through the cast pointer
// c-note: types inside unsafe.
fn f() -> void {
    var n: c_uint = 10;
    var data: [80]c_uchar = [0, ..];
    unsafe {
        var p: ptr [10]f64 = ((&data[0]) as ptr [80]c_uchar) as ptr [10]f64;
    }
}
