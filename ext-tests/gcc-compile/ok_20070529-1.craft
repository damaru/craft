// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070529-1.c
// tags: portable c89
// c-note: __u16 and __be16 are spelled c_ushort and u32 is spelled
// c-note: c_uint directly (u32 as an alias collides with a prelude
// c-note: name). The parameter named type is renamed type_val (type is
// c-note: reserved). __fswab16 is declared extern "C". The identity
// c-note: casts ((__u16)(__be16)v) are dropped. The uninitialised
// c-note: extent pointer is a null local stepped by the loop; the
// c-note: local named start is renamed start_val (reserved). The missing
// c-note: return is added as return 0. Uninitialised locals are zeroed.
struct hfs_extent {
    count: c_ushort
}
extern "C" {
    fn __fswab16(x: c_ushort) -> c_ushort;
}
fn hfs_free_fork(type_val: i32) -> i32 {
    var extent: ptr hfs_extent = null;
    var total_blocks: c_uint = 0;
    var blocks: c_uint = 0;
    var start_val: c_uint = 0;
    var res: i32 = 0;
    for (var i: i32 = 0; i < 3; i += 1) {
        unsafe {
            blocks = blocks + (__fswab16(extent[i as usize].count) as c_uint);
            extent = extent + 1;
        }
    }
    return 0;
}
