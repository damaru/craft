// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr109986.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the included tree-ssa/pr109986.c fns are inlined here;
// c-note: the v4si vector typedef is rewritten as the scalar
// c-note: array [4]i32 with elementwise ops in t21/t22. The
// c-note: memcmp size argument is (sizeof(b) != 0), i.e. 1 byte,
// c-note: so only the first byte of lane 0 is compared below.
// c-note: Large constants are built from u64 local consts cast
// c-note: to the C type; -1128276995UL is (0 - 1128276995) in
// c-note: c_ulong built from such a const.
extern "C" {
    fn abort() -> void;
}
fn t1_fn(a: i32, b: i32) -> i32 {
    return (((~a) | b) ^ a);
}
fn t2_fn(a: i32, b: c_uint) -> c_uint {
    return (((a as c_uint)) ^ (((~a) as c_uint) | b));
}
fn t3_fn(a: c_schar, b: c_schar) -> c_schar {
    var t: i32 = (((b as i32) | (~(a as i32))) ^ (a as i32));
    return t as c_schar;
}
fn t4_fn(a: c_schar, b: c_schar) -> c_uchar {
    var t: i32 = (((a as c_uchar) as i32) ^ ((b as i32) | (~(a as i32))));
    return t as c_uchar;
}
fn t5_fn(a: c_short, b: c_short) -> c_short {
    var t: i32 = (((a as i32)) ^ ((b as i32) | (~(a as i32))));
    return t as c_short;
}
fn t6_fn(a: c_short, b: c_short) -> c_ushort {
    var t: i32 = ((((a as c_ushort) as i32)) ^ ((b as i32) | (~(a as i32))));
    return t as c_ushort;
}
fn t7_fn(a: c_long, b: c_long) -> c_long {
    return (a ^ (b | (~a)));
}
fn t8_fn(a: c_long, b: c_ulong) -> c_ulong {
    return (((a as c_ulong)) ^ (b | (((~a)) as c_ulong)));
}
fn t9_fn(a: c_longlong, b: c_longlong) -> c_longlong {
    return (a ^ (b | (~a)));
}
fn t10_fn(a: c_longlong, b: c_longlong) -> c_ulonglong {
    return (((a as c_ulonglong)) ^ (((b as c_ulonglong)) | (((~a)) as c_ulonglong)));
}
fn t11_fn(a: i32, b: i32) -> i32 {
    var tv1: i32 = ~a;
    var tv2: i32 = tv1 | b;
    var tv3: i32 = tv2 ^ a;
    return tv3;
}
fn t12_fn(a: i32, b: c_uint) -> c_uint {
    var tv1: i32 = ~a;
    var tv2: c_uint = ((tv1 as c_uint) | b);
    var tv3: c_uint = (((a as c_uint)) ^ tv2);
    return tv3;
}
fn t13_fn(a: c_schar, b: c_schar) -> c_schar {
    var tv1: i32 = ~(a as i32);
    var tv2: i32 = (b as i32) | tv1;
    var tv3: i32 = tv2 ^ (a as i32);
    return tv3 as c_schar;
}
fn t14_fn(a: c_schar, b: c_schar) -> c_uchar {
    var tv1: i32 = ~(a as i32);
    var tv2: i32 = (b as i32) | tv1;
    var tv3: i32 = (((a as c_uchar) as i32) ^ tv2);
    return tv3 as c_uchar;
}
fn t15_fn(a: c_short, b: c_short) -> c_short {
    var tv1: i32 = ~(a as i32);
    var tv2: i32 = (b as i32) | tv1;
    var tv3: i32 = tv2 ^ (a as i32);
    return tv3 as c_short;
}
fn t16_fn(a: c_short, b: c_short) -> c_ushort {
    var tv1: i32 = ~(a as i32);
    var tv2: i32 = (b as i32) | tv1;
    var tv3: i32 = ((((a as c_ushort) as i32)) ^ tv2);
    return tv3 as c_ushort;
}
fn t17_fn(a: c_long, b: c_long) -> c_long {
    var tv1: c_long = ~a;
    var tv2: c_long = tv1 | b;
    var tv3: c_long = tv2 ^ a;
    return tv3;
}
fn t18_fn(a: c_long, b: c_ulong) -> c_ulong {
    var tv1: c_long = ~a;
    var tv2: c_ulong = (((tv1 as c_ulong)) | b);
    var tv3: c_ulong = (((a as c_ulong)) ^ tv2);
    return tv3;
}
fn t19_fn(a: c_longlong, b: c_longlong) -> c_longlong {
    var tv1: c_longlong = ~a;
    var tv2: c_longlong = tv1 | b;
    var tv3: c_longlong = tv2 ^ a;
    return tv3;
}
fn t20_fn(a: c_longlong, b: c_longlong) -> c_ulonglong {
    var tv1: c_longlong = ~a;
    var tv2: c_ulonglong = (((tv1 as c_ulonglong)) | ((b as c_ulonglong)));
    var tv3: c_ulonglong = (((a as c_ulonglong)) ^ tv2);
    return tv3;
}
fn t21_fn(a: [4]i32, b: [4]i32) -> [4]i32 {
    var r: [4]i32 = [0, ..];
    for (var i: i32 = 0; i < 4; i += 1) {
        r[i] = (a[i] ^ (b[i] | (~a[i])));
    }
    return r;
}
fn t22_fn(a: [4]i32, b: [4]i32) -> [4]i32 {
    var r: [4]i32 = [0, ..];
    for (var i2: i32 = 0; i2 < 4; i2 += 1) {
        var tv1: i32 = ~a[i2];
        var tv2: i32 = tv1 | b[i2];
        r[i2] = tv2 ^ a[i2];
    }
    return r;
}
fn main() -> i32 {
    const m1_u: u64 = 2136614690;
    const m2_u: u64 = 1136698390;
    const nm_u: u64 = 1128276995;
    const e2_u: u64 = 4294965567;
    const p6_u: u64 = 9176690219839792930;
    const q6_u: u64 = 3176690219839721234;
    const e9_u: u64 = 3175044472123688707;
    const e10_u: u64 = 15271699601585862909;
    var l_a: c_long = m1_u as c_long;
    var l_b: c_long = m2_u as c_long;
    var ul_b: c_ulong = m2_u as c_ulong;
    var ll_a: c_longlong = p6_u as c_longlong;
    var ll_b: c_longlong = q6_u as c_longlong;
    var exp_ul: c_ulong = (0 as c_ulong) - (nm_u as c_ulong);
    var exp_ll: c_longlong = (0 as c_longlong) - (e9_u as c_longlong);
    var neg18743: c_uint = 0 as c_uint - (18743 as c_uint);
    if (t1_fn(29789, 29477) != -28678) {
        abort();
    }
    if ((t2_fn(20196, neg18743) as c_ulong) != (e2_u as c_ulong)) {
        abort();
    }
    if (t3_fn(127 as c_schar, 99 as c_schar) != ((0 - 100) as c_schar)) {
        abort();
    }
    if (t4_fn(100 as c_schar, 53 as c_schar) != (219 as c_uchar)) {
        abort();
    }
    if (t5_fn(20100 as c_short, 1283 as c_short) != ((0 - 1025) as c_short)) {
        abort();
    }
    if (t6_fn(20100 as c_short, 10283 as c_short) != (63487 as c_ushort)) {
        abort();
    }
    if (t7_fn(l_a, l_b) != ((0 - 1128276995) as c_long)) {
        abort();
    }
    if (t8_fn(l_a, ul_b) != exp_ul) {
        abort();
    }
    if (t9_fn(ll_a, ll_b) != exp_ll) {
        abort();
    }
    if (t10_fn(ll_a, ll_b) != (e10_u as c_ulonglong)) {
        abort();
    }
    if (t11_fn(29789, 29477) != -28678) {
        abort();
    }
    if ((t12_fn(20196, neg18743) as c_ulong) != (e2_u as c_ulong)) {
        abort();
    }
    if (t13_fn(127 as c_schar, 99 as c_schar) != ((0 - 100) as c_schar)) {
        abort();
    }
    if (t14_fn(100 as c_schar, 53 as c_schar) != (219 as c_uchar)) {
        abort();
    }
    if (t15_fn(20100 as c_short, 1283 as c_short) != ((0 - 1025) as c_short)) {
        abort();
    }
    if (t16_fn(20100 as c_short, 10283 as c_short) != (63487 as c_ushort)) {
        abort();
    }
    if (t17_fn(l_a, l_b) != ((0 - 1128276995) as c_long)) {
        abort();
    }
    if (t18_fn(l_a, ul_b) != exp_ul) {
        abort();
    }
    if (t19_fn(ll_a, ll_b) != exp_ll) {
        abort();
    }
    if (t20_fn(ll_a, ll_b) != (e10_u as c_ulonglong)) {
        abort();
    }
    var a1: [4]i32 = [1, 2, 3, 4];
    var a2: [4]i32 = [6, 7, 8, 9];
    var r1: [4]i32 = [-1, -3, -1, -1];
    var b1: [4]i32 = t21_fn(a1, a2);
    var b2: [4]i32 = t22_fn(a1, a2);
    if ((b1[0] & 255) != (r1[0] & 255)) {
        abort();
    }
    if ((b2[0] & 255) != (r1[0] & 255)) {
        abort();
    }
    return 0;
}
