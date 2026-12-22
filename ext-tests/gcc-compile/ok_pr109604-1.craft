// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr109604-1.c
// tags: portable c89
var nilfs_bmap_find_target_seq_bmap: i32 = 0;
var nilfs_bmap_find_target_seq_bmap_0: c_ulong = 0;
fn nilfs_bmap_find_target_seq() -> c_ulong {
    var bv: i32 = 0;
    var b0v: c_ulong = 0;
    unsafe {
        bv = nilfs_bmap_find_target_seq_bmap;
        b0v = nilfs_bmap_find_target_seq_bmap_0;
    }
    var sum: c_ulong = b0v + (bv as c_ulong);
    var t: bool = (bv != 0) && (sum != (0 as c_ulong));
    if (t) {
        return sum;
    } else {
        return (0 as c_ulong);
    }
}
