// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080122-1.c
// tags: portable c89 gcc-ext
// c-note: the empty asm("") separators have no SafeC equivalent and are
// c-note: dropped (no operands or effects); the u16/u8 typedefs are
// c-note: dropped (u8 is a SafeC prelude name) and c_uchar is used
// c-note: directly; the string initialisers become c_uchar
// c-note: arrays ("\f" is the single byte 0x0c); index arithmetic is
// c-note: cast to usize and the shifts run in i32 before truncation to
// c-note: c_uchar; all pointer indexing is inside unsafe.
fn do_segfault(in_buf: ptr c_uchar, out_buf: ptr const c_uchar, len: i32) -> void {
    unsafe {
        for (var i: i32 = 0; i < len; i += 1) {
            var v: i32 = (out_buf[((2 * i) as usize)] as i32) | ((out_buf[(((2 * i) + 1) as usize)] as i32) << 8);
            in_buf[((2 * i) as usize)] = (v & 0xff) as c_uchar;
            in_buf[(((2 * i) + 1) as usize)] = (v >> 8) as c_uchar;
        }
    }
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var outbuf: [32]c_uchar = ['b' as c_uchar, 'u' as c_uchar, 'f' as c_uchar, 'f' as c_uchar, 'e' as c_uchar, 'r' as c_uchar, ' ' as c_uchar, ' ' as c_uchar, ' ' as c_uchar, ' ' as c_uchar, ' ' as c_uchar, 0 as c_uchar, ..];
    var inbuf: [32]c_uchar = [0x0c as c_uchar, ..];
    unsafe {
        do_segfault((&inbuf[0]) as ptr c_uchar, (&outbuf[0]) as ptr const c_uchar, 12);
    }
    return 0;
}
