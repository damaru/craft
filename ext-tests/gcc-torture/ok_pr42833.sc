// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42833.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __INT_LEAST8_TYPE__/__UINT_LEAST32_TYPE__ map to
// c_schar/c_uint and ssize_t to i32. The four identical
// c-note: do{}while(0) lane blocks are factored into one lane_op()
// c-note: helper applied to v1..v4 (same branches and shifts);
// c-note: sizeof(vsrc1.vN) * 8 folds to 8. The union type-punning
// c-note: conversions are unpack/pack helpers with union reads and
// c-note: writes in unsafe. Main's constants go through u32 locals
// c-note: cast to c_uint (E313).
extern "C" {
    fn abort() -> void;
}
struct neon_s8 {
    v1: c_schar,
    v2: c_schar,
    v3: c_schar,
    v4: c_schar
}
union ConvU {
    v: neon_s8,
    i: c_uint
}
fn unpack(arg: c_uint) -> neon_s8 {
    var conv: ConvU = ConvU { i: 0 };
    var r: neon_s8 = neon_s8 { v1: 0, v2: 0, v3: 0, v4: 0 };
    unsafe {
        conv.i = arg;
        r = conv.v;
    }
    return r;
}
fn pack(vd: neon_s8) -> c_uint {
    var conv: ConvU = ConvU { i: 0 };
    var r: c_uint = 0;
    unsafe {
        conv.v = vd;
        r = conv.i;
    }
    return r;
}
fn lane_op(src: c_schar, sh: c_schar) -> c_schar {
    var tmp: i32 = sh as i32;
    var sv: i32 = src as i32;
    if (tmp >= 8) {
        return 0;
    }
    if (tmp < 0 - 8) {
        return (sv >> 7) as c_schar;
    }
    if (tmp == 0 - 8) {
        var t2: i32 = (sv >> (tmp - 1)) as c_schar as i32;
        t2 += 1;
        return (t2 >> 1) as c_schar;
    }
    if (tmp < 0) {
        return ((sv + (1 << (0 - 1 - tmp))) >> (0 - tmp)) as c_schar;
    }
    return (sv << tmp) as c_schar;
}
fn helper_neon_rshl_s8(arg1: c_uint, arg2: c_uint) -> c_uint {
    var vsrc1: neon_s8 = unpack(arg1);
    var vsrc2: neon_s8 = unpack(arg2);
    var vdest: neon_s8 = neon_s8 { v1: 0, v2: 0, v3: 0, v4: 0 };
    vdest.v1 = lane_op(vsrc1.v1, vsrc2.v1);
    vdest.v2 = lane_op(vsrc1.v2, vsrc2.v2);
    vdest.v3 = lane_op(vsrc1.v3, vsrc2.v3);
    vdest.v4 = lane_op(vsrc1.v4, vsrc2.v4);
    return pack(vdest);
}
fn main() -> i32 {
    const a1: u32 = 0x05050505;
    const a2: u32 = 0x01010101;
    const er: u32 = 0x0a0a0a0a;
    var r: c_uint = helper_neon_rshl_s8(a1 as c_uint, a2 as c_uint);
    if (r != (er as c_uint)) {
        abort();
    }
    return 0;
}
