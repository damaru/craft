// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71693.c
// tags: portable c89
// c-note: The byte-swap body is sequenced through typed temporaries:
// c-note: each (unsigned short) cast is an as cast, the 0x00ffU masks
// c-note: are typed c_ushort literals, and the shift amounts are
// c-note: spelled in the c_ushort operand type. The global v is
// c-note: written inside unsafe.
var v: c_ushort = 0 as c_ushort;
fn foo(x: i32) -> void {
    unsafe {
        var t: c_ushort = ((1 | (x & 112) | 256) as c_ushort);
        var lo: c_ushort = (t & (255 as c_ushort));
        var hi: c_ushort = ((t >> (8 as c_ushort)) & (255 as c_ushort));
        v = ((lo << (8 as c_ushort)) | hi);
    }
}
