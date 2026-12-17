// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/980726-1.c
// tags: portable c89 gcc-ext
// c-note: static __inline__ becomes a plain fn. The integer-to-
// c-note: pointer cast of 1 and the write through it are inside
// c-note: unsafe, sequenced through a local pointer.
fn BCD(binval: c_uchar) -> c_uchar {
    if (binval > (99 as c_uchar)) {
        return (153 as c_uchar);
    }
    var t: i32 = (((binval as i32) / 10) << 4) | ((binval as i32) % 10);
    return t as c_uchar;
}
fn int1a(i: c_uchar) -> void {
    var p: ptr c_uchar = null;
    unsafe {
        p = (1 as usize) as ptr c_uchar;
        *p = BCD(i);
    }
}
