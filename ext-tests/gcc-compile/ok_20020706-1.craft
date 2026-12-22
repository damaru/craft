// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020706-1.c
// tags: portable c89 needs-libc
// c-note: file-scope var globals are read/written inside unsafe; field
// c-note: access through pb is explicit (*pb).v1; the repeated byte-swap
// c-note: expression is sequenced into temporaries with masks built by
// c-note: shifts (the 0xff000000 literal would trip E313).
struct s1 {
    v1: c_ushort,
    v2: ptr c_uchar,
}
extern "C" {
    fn bar(hdb: ptr const s1) -> void;
    fn foo() -> ptr c_uchar;
}
var sn: c_uint = 0;
var hdb: ptr s1 = null;
var pb: ptr s1 = null;
var len: c_ushort = 0;
fn crashIt() -> c_uint {
    var p: ptr c_uchar = null;
    var nsn: c_uint = 0;
    var cnt: c_ushort = 0;
    var snv: c_uint = 0;
    unsafe {
        snv = sn;
    }
    if (snv != (0 as c_uint)) {
        return 1;
    }
    var lenv: c_ushort = 0;
    unsafe {
        lenv = len;
    }
    if (lenv < (12 as c_ushort)) {
        return 1;
    }
    var pbv: ptr s1 = null;
    unsafe {
        pbv = pb;
    }
    var pbv1: c_ushort = 0;
    var pbv2: ptr c_uchar = null;
    unsafe {
        pbv1 = (*pbv).v1;
        pbv2 = (*pbv).v2;
    }
    if (pbv1 >= (8 as c_ushort)) {
        p = pbv2;
    } else {
        p = foo();
    }
    if (p == null) {
        return 1;
    }
    var w: c_uint = 0;
    unsafe {
        w = *(p as ptr c_uint);
    }
    var m1: c_uint = 255;
    var b0: c_uint = w & m1;
    b0 = b0 << 24;
    var mA: c_uint = 255;
    mA = mA << 8;
    var b1: c_uint = w & mA;
    b1 = b1 << 8;
    var mB: c_uint = mA;
    mB = mB << 8;
    var b2: c_uint = w & mB;
    b2 = b2 >> 8;
    var mC: c_uint = mB;
    mC = mC << 8;
    var b3: c_uint = w & mC;
    b3 = b3 >> 24;
    nsn = b0 | b1;
    nsn = nsn | b2;
    nsn = nsn | b3;
    unsafe {
        p = p + 4;
    }
    var w2: c_uint = 0;
    unsafe {
        w2 = *(p as ptr c_uint);
    }
    var c0: c_uint = w2 & m1;
    c0 = c0 << 24;
    var c1: c_uint = w2 & mA;
    c1 = c1 << 8;
    var c2: c_uint = w2 & mB;
    c2 = c2 >> 8;
    var c3: c_uint = w2 & mC;
    c3 = c3 >> 24;
    var xval: c_uint = c0 | c1;
    xval = xval | c2;
    xval = xval | c3;
    cnt = (xval & (65535 as c_uint)) as c_ushort;
    var cnt_i: i32 = cnt as i32;
    var expected: c_ushort = (12 + (cnt_i * 56)) as c_ushort;
    if (lenv != expected || nsn == (0 as c_uint)) {
        var hv: ptr s1 = null;
        unsafe {
            hv = hdb;
        }
        var hvc: ptr const s1 = null;
        unsafe {
            hvc = hv as ptr const s1;
        }
        bar(hvc);
        return 1;
    }
    return 0;
}
