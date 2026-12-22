// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20121220-1.c
// tags: portable c89 gcc-ext
// c-note: the uint8_t/uint32_t typedefs are spelled with the
// c_uchar/c_uint types directly, and the always_inline attribute
// c-note: is dropped. The dereference and ~ are sequenced through
// c-note: locals inside unsafe.
fn rop_8_notsrc_or_dst(dst: ptr c_uchar, src: c_uchar) -> void {
    var dv: c_uchar = 0;
    unsafe {
        dv = *dst;
    }
    var nv: i32 = ((0 - (src as i32) - 1) | (dv as i32));
    unsafe {
        *dst = nv as c_uchar;
    }
}
fn cirrus_colorexpand_notsrc_or_dst_8(dst: ptr c_uchar, bits: i32) -> void {
    var src: c_uchar = 0;
    var colors: [2]c_uint = [0, 0];
    src = colors[bits as usize] as c_uchar;
    rop_8_notsrc_or_dst(dst, src);
}
