// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr109938.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the included tree-ssa/pr109938.c fns are inlined here;
// c-note: the v4si vector typedef is rewritten as the scalar
// c-note: array [4]i32 with elementwise ops in t14/t15. The
// c-note: memcmp size argument is (sizeof(b) != 0), i.e. 1 byte,
// c-note: so only the first byte of lane 0 is compared below.
// c-note: Large constants are built from u64 local consts cast
// c-note: to the C type (literals exceed the i32 range).
extern "C" {
    fn abort() -> void;
}
fn t1_fn(a: i32, b: i32, c: i32) -> i32 {
    return (((a ^ c) & b) | a);
}
fn t2_fn(a: i32, b: c_uint, c: i32) -> c_uint {
    var ac: c_uint = (a ^ c) as c_uint;
    return ((ac & b) | (a as c_uint));
}
fn t3_fn(a: c_ulong, b: c_long, c: c_ulong) -> c_ulong {
    return (((a ^ c) & (b as c_ulong)) | a);
}
fn t4_fn(a: c_short, b: c_ushort, c: c_ushort) -> c_ushort {
    var t: i32 = ((a as i32) ^ (c as i32)) & (b as i32);
    return ((t | (a as i32)) as c_ushort);
}
fn t5_fn(a: c_uchar, b: c_schar, c: c_schar) -> c_uchar {
    var t: i32 = ((a as i32) ^ (c as i32)) & (b as i32);
    return ((t | (a as i32)) as c_uchar);
}
fn t6_fn(a: c_longlong, b: c_longlong, c: c_longlong) -> c_longlong {
    var ac: c_ulonglong = (a ^ c) as c_ulonglong;
    var r: c_ulonglong = ((ac & (b as c_ulonglong)) | (a as c_ulonglong));
    return r as c_longlong;
}
fn t7_fn(a: i32, b: i32, c: i32) -> i32 {
    var tv1: i32 = a ^ c;
    var tv2: i32 = tv1 & b;
    var tv3: i32 = tv2 | a;
    return tv3;
}
fn t8_fn(a: i32, b: c_uint, c: i32) -> i32 {
    var tv1: i32 = a ^ c;
    var tv2: i32 = tv1 & (b as i32);
    var tv3: i32 = tv2 | a;
    return tv3;
}
fn t9_fn(a: c_uint, b: c_uint, c: i32) -> c_uint {
    var tv1: c_uint = ((a as i32) ^ c) as c_uint;
    var tv2: c_uint = tv1 & b;
    var tv3: c_uint = tv2 | a;
    return tv3;
}
fn t10_fn(a: c_ulong, b: c_long, c: c_ulong) -> c_ulong {
    var tv1: c_ulong = a ^ c;
    var tv2: c_ulong = tv1 & (b as c_ulong);
    var tv3: c_ulong = tv2 | a;
    return tv3;
}
fn t11_fn(a: c_short, b: c_ushort, c: c_short) -> c_ushort {
    var tv1: c_short = (((a as i32) ^ (c as i32)) as c_short);
    var tv2: c_ushort = (((tv1 as i32) & (b as i32)) as c_ushort);
    var tv3: c_ushort = (((tv2 as i32) | (a as i32)) as c_ushort);
    return tv3;
}
fn t12_fn(a: c_schar, b: c_uchar, c: c_schar) -> c_uchar {
    var tv1: c_schar = (((a as i32) ^ (c as i32)) as c_schar);
    var tv2: c_uchar = (((tv1 as i32) & (b as i32)) as c_uchar);
    var tv3: c_uchar = (((tv2 as i32) | (a as i32)) as c_uchar);
    return tv3;
}
fn t13_fn(a: c_longlong, b: c_longlong, c: c_longlong) -> c_ulonglong {
    var tv1: c_longlong = a ^ c;
    var tv2: c_ulonglong = ((tv1 as c_ulonglong) & (b as c_ulonglong));
    var tv3: c_ulonglong = (tv2 | (a as c_ulonglong));
    return tv3;
}
fn t14_fn(a: [4]i32, b: [4]i32, c: [4]i32) -> [4]i32 {
    var r: [4]i32 = [0, ..];
    for (var i: i32 = 0; i < 4; i += 1) {
        r[i] = (((a[i] ^ c[i]) & b[i]) | a[i]);
    }
    return r;
}
fn t15_fn(a: [4]i32, b: [4]i32, c: [4]i32) -> [4]i32 {
    var r: [4]i32 = [0, ..];
    for (var i2: i32 = 0; i2 < 4; i2 += 1) {
        var tv1: i32 = a[i2] ^ c[i2];
        var tv2: i32 = tv1 & b[i2];
        r[i2] = tv2 | a[i2];
    }
    return r;
}
fn main() -> i32 {
    const c1_u: u64 = 2136614690;
    const c2_u: u64 = 1136698390;
    const c3_u: u64 = 2123767997;
    const c4_u: u64 = 4136614690;
    const e3_u: u64 = 2145003318;
    const e10_u: u64 = 4284131106;
    const a6_u: u64 = 9176690219839792930;
    const b6_u: u64 = 3176690219839721234;
    const c6_u: u64 = 5671738468274920831;
    const e6_u: u64 = 9177833729112616754;
    const e13_u: u64 = 9221726284835125102;
    if (t1_fn(29789, 29477, 23942) != 30045) {
        abort();
    }
    if ((t2_fn(-20196, 18743 as c_uint, -32901) as i32) != -1729) {
        abort();
    }
    if (t3_fn(c1_u as c_ulong, c2_u as c_long, c3_u as c_ulong) != (e3_u as c_ulong)) {
        abort();
    }
    if (t4_fn(29789 as c_short, 29477 as c_ushort, 23942 as c_ushort) != (61171 as c_ushort)) {
        abort();
    }
    if (t5_fn(127 as c_uchar, 99 as c_schar, 43 as c_schar) != (127 as c_uchar)) {
        abort();
    }
    if (t6_fn(a6_u as c_longlong, b6_u as c_longlong, c6_u as c_longlong) != (e6_u as c_longlong)) {
        abort();
    }
    if (t7_fn(29789, 29477, 23942) != 30045) {
        abort();
    }
    if (t8_fn(23489, 99477 as c_uint, 87942) != 90053) {
        abort();
    }
    if (t9_fn(10489 as c_uint, 66477 as c_uint, -73313) != (10749 as c_uint)) {
        abort();
    }
    var t10b: c_long = 0 as c_long - (c2_u as c_long);
    if (t10_fn(c1_u as c_ulong, t10b, c4_u as c_ulong) != (e10_u as c_ulong)) {
        abort();
    }
    if (t11_fn(29789 as c_short, 29477 as c_ushort, 12345 as c_short) != (29821 as c_ushort)) {
        abort();
    }
    if (t12_fn((0 - 120) as c_schar, 98 as c_uchar, (0 - 73) as c_schar) != (170 as c_uchar)) {
        abort();
    }
    var nb6: c_longlong = (0 as c_longlong) - (b6_u as c_longlong);
    if (t13_fn(a6_u as c_longlong, nb6, c6_u as c_longlong) != (e13_u as c_ulonglong)) {
        abort();
    }
    var a1: [4]i32 = [29789, -20196, 23489, 10489];
    var a2: [4]i32 = [29477, 18743, 99477, 66477];
    var a3: [4]i32 = [23942, -32901, 87942, -73313];
    var r1: [4]i32 = [30045, 63807, 90053, 10749];
    var b1: [4]i32 = t14_fn(a1, a2, a3);
    var b2: [4]i32 = t15_fn(a1, a2, a3);
    if ((b1[0] & 255) != (r1[0] & 255)) {
        abort();
    }
    if ((b2[0] & 255) != (r1[0] & 255)) {
        abort();
    }
    return 0;
}
