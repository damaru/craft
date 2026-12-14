// source: refs/zig/test/behavior/generics.zig
// tags: portable zig
// c-note: generics/anytype/comptime-type functions have no SafeC spelling; monomorphised instances kept as concrete max/add helpers for i32/u8/u32/f32/f64, size checks kept as sizeof sums, generic struct/list limbs dropped, expect() failures become return 1
fn max_i32(a: i32, b: i32) -> i32 {
    if (a > b) {
        return a;
    }
    return b;
}

fn max_u8(a: c_uchar, b: c_uchar) -> c_uchar {
    if (a > b) {
        return a;
    }
    return b;
}

fn max_u32(a: c_uint, b: c_uint) -> c_uint {
    if (a > b) {
        return a;
    }
    return b;
}

fn max_f32(a: f32, b: f32) -> f32 {
    if (a > b) {
        return a;
    }
    return b;
}

fn max_f64(a: f64, b: f64) -> f64 {
    if (a > b) {
        return a;
    }
    return b;
}

fn add_i32(a: i32, b: i32) -> i32 {
    return a + b;
}

struct ExtraData {
    data: i32,
    end: usize,
}

fn main() -> i32 {
    var x: usize = 0;
    x += sizeof(i32);
    x += sizeof(bool);
    x += sizeof(bool);
    if (x != 6) {
        return 1;
    }
    var t1: i32 = 3;
    var t2: i32 = -1;
    var e3: i32 = 3;
    if (max_i32(t1, t2) != e3) {
        return 1;
    }
    var u1v: c_uchar = 1;
    var u2v: c_uchar = 100;
    var e100: c_uchar = 100;
    if (max_u8(u1v, u2v) != e100) {
        return 1;
    }
    var f1v: f32 = 0.123;
    var f2v: f32 = 0.456;
    if (max_f32(f1v, f2v) != f2v) {
        return 1;
    }
    var e5: i32 = 5;
    if (add_i32(2, 3) != e5) {
        return 1;
    }
    var big1: c_uint = 1234;
    var big2: c_uint = 5678;
    if (max_u32(big1, big2) != big2) {
        return 1;
    }
    var g1: c_uint = 34;
    var g2: c_uint = 12;
    if (max_u32(g1, g2) != g1) {
        return 1;
    }
    var d1: f64 = 0.43;
    var d2: f64 = 0.49;
    if (max_f64(d1, d2) != d2) {
        return 1;
    }
    var m1: i32 = 12;
    var m2: i32 = 34;
    if (max_i32(m1, m2) != m2) {
        return 1;
    }
    var h1: f64 = 1.2;
    var h2: f64 = 3.4;
    if (max_f64(h1, h2) != h2) {
        return 1;
    }
    var extra: ExtraData = ExtraData { data: 1234, end: 5678 };
    if (extra.data != 1234) {
        return 1;
    }
    return 0;
}
