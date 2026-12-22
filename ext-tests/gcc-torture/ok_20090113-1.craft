// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090113-1.c
// tags: portable c89 needs-libc
// c-note: Anonymous-like typedef structs keep their C tag names. do-while becomes
// c-note: while (true) with the count check at the end. Field accesses through
// c-note: the ptr parameters use local copies inside unsafe.
struct descriptor_dimension { stride: i32, lbound: i32, ubound: i32 }
struct gfc_array_i4 { data: ptr i32, dtype: i32, dim: [7]descriptor_dimension }
fn msum_i4(retarray: ptr gfc_array_i4, array: ptr gfc_array_i4, pdim: ptr i32) -> void {
    var rp: ptr gfc_array_i4 = retarray;
    var ap: ptr gfc_array_i4 = array;
    var pp: ptr i32 = pdim;
    var count: [7]i32 = [0, ..];
    var extent: [7]i32 = [0, ..];
    var dest: ptr i32 = null;
    var base: ptr i32 = null;
    unsafe {
        var dim: i32 = (*pp) - 1;
        var len: i32 = (*ap).dim[dim as usize].ubound + 1 - (*ap).dim[dim as usize].lbound;
        var n: i32 = 0;
        while (n < dim) {
            extent[n as usize] = (*ap).dim[n as usize].ubound + 1 - (*ap).dim[n as usize].lbound;
            count[n as usize] = 0;
            n += 1;
        }
        dest = (*rp).data;
        base = (*ap).data;
        while (true) {
            var result: i32 = 0;
            var m: i32 = 0;
            while (m < len) {
                result += *base;
                base = base + 1;
                m += 1;
            }
            *dest = result;
            count[0] += 1;
            dest = dest + 1;
            if (count[0] == extent[0]) {
                break;
            }
        }
    }
    return;
}
fn main() -> i32 {
    var rdata: [3]i32 = [0, 0, 0];
    var adata: [9]i32 = [0, ..];
    var retarray: gfc_array_i4 = gfc_array_i4 { data: (&rdata[0]) as ptr i32, dtype: 265, dim: [descriptor_dimension { stride: 1, lbound: 1, ubound: 3 }, ..] };
    var arrayv: gfc_array_i4 = gfc_array_i4 { data: (&adata[0]) as ptr i32, dtype: 266, dim: [descriptor_dimension { stride: 1, lbound: 1, ubound: 3 }, descriptor_dimension { stride: 3, lbound: 1, ubound: 3 }, ..] };
    var dimv: i32 = 2;
    msum_i4((&retarray) as ptr gfc_array_i4, (&arrayv) as ptr gfc_array_i4, (&dimv) as ptr i32);
    return 0;
}
