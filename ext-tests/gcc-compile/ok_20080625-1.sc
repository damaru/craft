// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080625-1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: the dg lines are dropped (harness options). foo is declared
// c-note: extern "C". __builtin_memmove is rewritten as libc memmove
// c-note: via cinclude string.h. peakbuf is a var global with the C
// c-note: array sizes; the multidimensional zero-fill is spelled
// c-note: [[0, ..], ..]. Fields are read inside unsafe and sequenced
// c-note: through locals before the memmove.
use st = cinclude("string.h");
struct peakbufStruct {
    lnum: [5000]c_uint,
    lscan: [5000][4000]i32,
    lmz: [5000][4000]f64,
    lint: [5000][4000]f64,
    PeaksInBuf: i32,
    freelists: [350000]c_uchar,
    freelistl: [5000]c_uchar,
    LastFreeL: c_uint
}
var peakbuf: peakbufStruct = peakbufStruct { lnum: [0, ..], lscan: [[0, ..], ..], lmz: [[0.0, ..], ..], lint: [[0.0, ..], ..], PeaksInBuf: 0, freelists: [0, ..], freelistl: [0, ..], LastFreeL: 0 };
extern "C" {
    fn foo(x: i32) -> void;
}
fn findmzROI(i: i32, p_scan: ptr i32) -> void {
    var pib: i32 = 0;
    var sp: ptr const void = null;
    var nn: c_uint = 0;
    var dp: ptr void = null;
    unsafe {
        pib = peakbuf.PeaksInBuf;
        sp = (&peakbuf.lscan[i as usize][0 as usize]) as ptr const void;
        nn = peakbuf.lnum[i as usize];
        dp = p_scan as ptr void;
    }
    foo(pib);
    st.memmove(dp, sp, (nn as usize) * sizeof(i32));
}
