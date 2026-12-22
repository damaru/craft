// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr23324.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the A(x) macro is expanded to repeated if/abort checks.
// c-note: C bit-fields are used only as integer packing whose values
// c-note: fit their widths (8/9/2/4, 858, 305), so they become plain
// c-note: i32 fields; ev6/fv6/gv6 keep their C types. The empty union
// c-note: at6/ct7 become struct dummy6/dummy7 returning a dummy value.
// c-note: The zero-length float lv7[0] member is dropped. The pointer
// c-note: (int *)358273621U in wv6 is built in main inside unsafe
// c-note: (integer-to-pointer casts need unsafe) and wv6.tv6 starts
// c-note: null. Float-bearing globals are var (item-level const
// c-note: aggregates with floats are E603) and all their accesses are
// c-note: in unsafe. Large c_uint/c_ulong literals that would be E313
// c-note: in c_* literal context are composed via u32 casts.
extern "C" {
    fn abort() -> void;
}
struct dummy6 { x: i32 }
struct dummy7 { x: i32 }
union ct6 { hv6: c_long, iv6: f32, jv6: f32 }
union dt6 { kv6: f64, lv6: f32 }
struct bt6 {
    av6: i32,
    bv6: i32,
    cv6: i32,
    dv6: i32,
    ev6: c_uchar,
    fv6: c_uint,
    gv6: c_long
}
struct et6 {
    mv6: bt6,
    nv6: c_ulong,
    ov6: i32,
    pv6: i32,
    qv6: i32,
    rv6: i32,
    sv6: ct6,
    tv6: ptr i32,
    uv6: dt6
}
var vv6: dummy6 = dummy6 { x: 0 };
var wv6: et6 = et6 {
    mv6: bt6 {
        av6: 8,
        bv6: 9,
        cv6: 2,
        dv6: 4,
        ev6: 16 as c_uchar,
        fv6: (67426805 as u32) as c_uint,
        gv6: 1047191860 as c_long
    },
    nv6: 1366022414 as c_ulong,
    ov6: 858,
    pv6: 1,
    qv6: 1,
    rv6: 305,
    sv6: ct6 { hv6: 1069379046 as c_long },
    tv6: null,
    uv6: dt6 { kv6: 3318.041978 }
};
var xv6: f64 = 19239.101269;
var yv6: c_longlong = 1207859169 as c_longlong;
var zv6: i32 = 660195606;
fn callee_af6(ap6: et6, bp6: f64, cp6: c_longlong, dp6: i32) -> dummy6 {
    unsafe {
        if (wv6.mv6.av6 != ap6.mv6.av6) { abort(); }
        if (wv6.mv6.bv6 != ap6.mv6.bv6) { abort(); }
        if (wv6.mv6.cv6 != ap6.mv6.cv6) { abort(); }
        if (wv6.mv6.dv6 != ap6.mv6.dv6) { abort(); }
        if (wv6.mv6.ev6 != ap6.mv6.ev6) { abort(); }
        if (wv6.mv6.fv6 != ap6.mv6.fv6) { abort(); }
        if (wv6.mv6.gv6 != ap6.mv6.gv6) { abort(); }
        if (wv6.nv6 != ap6.nv6) { abort(); }
        if (wv6.ov6 != ap6.ov6) { abort(); }
        if (wv6.pv6 != ap6.pv6) { abort(); }
        if (wv6.qv6 != ap6.qv6) { abort(); }
        if (wv6.rv6 != ap6.rv6) { abort(); }
        if (wv6.sv6.hv6 != ap6.sv6.hv6) { abort(); }
        if (wv6.tv6 != ap6.tv6) { abort(); }
        if (wv6.uv6.kv6 != ap6.uv6.kv6) { abort(); }
        if (xv6 != bp6) { abort(); }
        if (yv6 != cp6) { abort(); }
        if (zv6 != dp6) { abort(); }
        return vv6;
    }
}
fn caller_bf6() -> void {
    unsafe {
        var bav6: dummy6 = callee_af6(wv6, xv6, yv6, zv6);
    }
}
struct dt7 { iv7: f32, jv7: c_ushort }
struct et7 {
    kv7: dt7,
    mv7: i32,
    nv7: c_short,
    ov7: f64,
    pv7: f32
}
union ft7 { qv7: f32, rv7: ptr f32, sv7: ptr c_uint }
struct gt7 { tv7: f64 }
var uv7: c_uchar = 70 as c_uchar;
var vv7: f32 = 96636.982442;
var wv7: f64 = 28450.711801;
var xv7: dummy7 = dummy7 { x: 0 };
var yv7: et7 = et7 {
    kv7: dt7 { iv7: 30135.996213, jv7: 42435 as c_ushort },
    mv7: 170,
    nv7: 22116 as c_short,
    ov7: 26479.628148,
    pv7: 4082.960685
};
var zv7: ft7 = ft7 { qv7: 5042.227886 };
var bav7: i32 = 1345451862;
var bbv7: gt7 = gt7 { tv7: 47875.491954 };
var bcv7: [1]c_long = [1732133482 as c_long];
var bdv7: c_longlong = 381678602 as c_longlong;
fn callee_af7(ap7: f32, bp7: f64, cp7: dummy7, dp7: et7, ep7: ft7, fp7: i32, gp7: gt7, hp7: [1]c_long, ip7: c_longlong) -> c_uchar {
    unsafe {
        if (vv7 != ap7) { abort(); }
        if (wv7 != bp7) { abort(); }
        if (yv7.kv7.iv7 != dp7.kv7.iv7) { abort(); }
        if (yv7.kv7.jv7 != dp7.kv7.jv7) { abort(); }
        if (yv7.mv7 != dp7.mv7) { abort(); }
        if (yv7.nv7 != dp7.nv7) { abort(); }
        if (yv7.ov7 != dp7.ov7) { abort(); }
        if (yv7.pv7 != dp7.pv7) { abort(); }
        if (zv7.qv7 != ep7.qv7) { abort(); }
        if (bav7 != fp7) { abort(); }
        if (bbv7.tv7 != gp7.tv7) { abort(); }
        if (bcv7[0] != hp7[0]) { abort(); }
        if (bdv7 != ip7) { abort(); }
        return uv7;
    }
}
fn caller_bf7() -> void {
    unsafe {
        var bev7: c_uchar = callee_af7(vv7, wv7, xv7, yv7, zv7, bav7, bbv7, bcv7, bdv7);
        if (uv7 != bev7) { abort(); }
    }
}
fn main() -> i32 {
    unsafe {
        wv6.tv6 = ((358273621 as u32) as usize) as ptr i32;
    }
    caller_bf6();
    caller_bf7();
    return 0;
}
