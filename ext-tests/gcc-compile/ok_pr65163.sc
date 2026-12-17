// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr65163.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: __attribute__((packed)) becomes pragma(align(1)) on each union;
// c-note: the unions are single-member so the byte layout is unchanged.
// c-note: __builtin_bswap32 and __builtin_bswap16 are incidental and are
// c-note: spelled out with shifts and masks.
pragma(align(1))
union unaligned_32 {
    l: c_uint
}
pragma(align(1))
union unaligned_16 {
    l: c_ushort
}
fn test_00(buf: ptr c_uchar, bits_per_component: i32) -> i32 {
    var v: c_uint = 0 as c_uint;
    if (bits_per_component == 10) {
        v = 1 as c_uint;
    }
    var sw: c_uint = (((v & (255 as c_uint)) << 24) | (((v & (65280 as c_uint)) << 8) | (((v >> 8) & (65280 as c_uint)) | (v >> 24))));
    unsafe {
        (*(buf as ptr unaligned_32)).l = sw;
    }
    return 0;
}
fn test_01(buf: ptr c_uchar, bits_per_component: i32) -> i32 {
    var v: c_ushort = 0 as c_ushort;
    if (bits_per_component == 10) {
        v = 1 as c_ushort;
    }
    var sw: c_ushort = (((v & (255 as c_ushort)) << 8) | (v >> 8));
    unsafe {
        (*(buf as ptr unaligned_16)).l = sw;
    }
    return 0;
}
