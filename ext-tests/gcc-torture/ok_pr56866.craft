// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr56866.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the #if on char/long long/int/short sizes resolves to the
// c-note: taken branch. __builtin_memset(..., 0, sizeof ...) becomes
// c-note: the zero array initializers, and the asm volatile barriers
// c-note: are dropped. sizeof(wq[0]) * __CHAR_BIT__ - 8 folds to the
// c-note: literal shift amounts 56/24/7/3. The 64-bit constants are
// c-note: composed from 16-bit chunks as c_ulonglong (larger hex
// c-note: literals are rejected, E313). __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var wq: [256]c_ulonglong = [0 as c_ulonglong, ..];
    var rq: [256]c_ulonglong = [0 as c_ulonglong, ..];
    var wi: [256]c_uint = [0 as c_uint, ..];
    var ri: [256]c_uint = [0 as c_uint, ..];
    var ws: [256]c_ushort = [0 as c_ushort, ..];
    var rs: [256]c_ushort = [0 as c_ushort, ..];
    var wc: [256]c_uchar = [0 as c_uchar, ..];
    var rc: [256]c_uchar = [0 as c_uchar, ..];
    wq[0] = (((291 as c_ulonglong * (65536 as c_ulonglong)) + (17767 as c_ulonglong)) * (65536 as c_ulonglong) + (35243 as c_ulonglong)) * (65536 as c_ulonglong) + (52719 as c_ulonglong);
    wi[0] = (0x01234567 as i32) as c_uint;
    ws[0] = (0x4567 as i32) as c_ushort;
    wc[0] = (0x73 as i32) as c_uchar;
    for (var t: i32 = 0; t < 256; t += 1) {
        rq[t as usize] = (wq[t as usize] >> (8 as c_ulonglong)) | (wq[t as usize] << (56 as c_ulonglong));
    }
    for (var t2: i32 = 0; t2 < 256; t2 += 1) {
        ri[t2 as usize] = (wi[t2 as usize] >> (8 as c_uint)) | (wi[t2 as usize] << (24 as c_uint));
    }
    for (var t3: i32 = 0; t3 < 256; t3 += 1) {
        rs[t3 as usize] = (ws[t3 as usize] >> (9 as c_ushort)) | (ws[t3 as usize] << (7 as c_ushort));
    }
    for (var t4: i32 = 0; t4 < 256; t4 += 1) {
        rc[t4 as usize] = (wc[t4 as usize] >> (5 as c_uchar)) | (wc[t4 as usize] << (3 as c_uchar));
    }
    var erq: c_ulonglong = (((61201 as c_ulonglong * (65536 as c_ulonglong)) + (9029 as c_ulonglong)) * (65536 as c_ulonglong) + (26473 as c_ulonglong)) * (65536 as c_ulonglong) + (43981 as c_ulonglong);
    if (rq[0] != erq || rq[1] != (0 as c_ulonglong)) {
        abort();
    }
    if (ri[0] != ((0x67012345 as i32) as c_uint) || ri[1] != (0 as c_uint)) {
        abort();
    }
    if (rs[0] != ((0xb3a2 as i32) as c_ushort) || rs[1] != (0 as c_ushort)) {
        abort();
    }
    if (rc[0] != ((0x9b as i32) as c_uchar) || rc[1] != (0 as c_uchar)) {
        abort();
    }
    return 0;
}
