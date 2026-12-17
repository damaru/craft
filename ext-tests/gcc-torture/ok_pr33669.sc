// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33669.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the _RNDUP/_RNDDOWN macros become plain fn helpers taking
// c-note: c_longlong and c_uint values with explicit casts. Field
// c-note: access through the ptr parameter goes through a copied
// c-note: local pointer inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct foo_t {
    blksz: c_uint,
    bf_cnt: c_uint
}
fn rnddown(x: c_longlong, unit: c_longlong) -> c_longlong {
    return x - (x % unit);
}
fn rndup(x: c_ulonglong, unit: c_uint) -> c_uint {
    var u: c_ulonglong = unit as c_ulonglong;
    var r: c_ulonglong = (((x + u - (1 as c_ulonglong)) / u) * u);
    return r as c_uint;
}
fn foo(pxp: ptr foo_t, offset: c_longlong, extent: c_uint) -> c_longlong {
    var q: ptr foo_t = pxp;
    var blksz: c_uint = 0 as c_uint;
    var bf_cnt: c_uint = 0 as c_uint;
    unsafe {
        blksz = (*q).blksz;
        bf_cnt = (*q).bf_cnt;
    }
    var blkoffset: c_longlong = rnddown(offset, blksz as c_longlong);
    var diff: c_uint = (offset - blkoffset) as c_uint;
    var blkextent: c_uint = rndup((diff as c_ulonglong) + (extent as c_ulonglong), blksz);
    if (blksz < blkextent) {
        return -1;
    }
    if (bf_cnt > blksz) {
        unsafe {
            (*q).bf_cnt = blksz;
        }
    }
    return blkoffset;
}
fn main() -> i32 {
    var x: foo_t = foo_t { blksz: 0 as c_uint, bf_cnt: 0 as c_uint };
    x.blksz = 8192 as c_uint;
    x.bf_cnt = 0 as c_uint;
    var xx: c_longlong = foo((&x) as ptr foo_t, 0 as c_longlong, 4096 as c_uint);
    if (xx != (0 as c_longlong)) {
        abort();
    }
    return 0;
}
