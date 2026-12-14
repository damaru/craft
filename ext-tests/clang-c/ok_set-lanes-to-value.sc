// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/set-lanes-to-value.c
// tags: sema aarch64
// review: ok
// c-note: upstream checks that vdup_lane/vdupq_lane/vdup_laneq lane indices
// outside the lane count are errors. SafeC has no arm_neon.h, no vector
// types (array params/returns do not lower: E600-slice), and no intrinsics,
// so: each vector type becomes an array type alias (int8x8_t = [8]c_schar
// etc., as in ok_aarch64-neon-vector-types.sc, used only inside the test
// fns' comments) but the test fns take scalar element params instead of
// vectors (s8/s16/s32/s64/u8/u16/u32/u64/p8/p16/p64 element types map to
// c_schar/c_short/i32/c_longlong/c_uchar/c_ushort/c_uint/c_ulonglong/
// c_ulonglong; f32/f64 stay f32/f64), each intrinsic becomes a stub fn of
// the same name taking (elem, lane: i32) and returning elem, keeping only
// the in-range calls (lane 0 and lane max); the out-of-range calls (lane
// -1 and lane count) are dropped since an ok_ file must check clean and
// there is no lane-range diagnostic to preserve. Each test fn assigns the
// stub results to a local of the element type and returns (r as i32) (1
// for the f32/f64 tests where the lane-0 value 1.0/2.0 is returned), so
// main can call all thirteen and check the sum. main is added.
fn vdup_lane_s8(a: c_schar, lane: i32) -> c_schar { return a; }
fn vdupq_lane_s8(a: c_schar, lane: i32) -> c_schar { return a; }
fn vdup_laneq_s8(a: c_schar, lane: i32) -> c_schar { return a; }
fn vdupq_laneq_s8(a: c_schar, lane: i32) -> c_schar { return a; }
fn vdup_lane_s16(a: c_short, lane: i32) -> c_short { return a; }
fn vdupq_lane_s16(a: c_short, lane: i32) -> c_short { return a; }
fn vdup_laneq_s16(a: c_short, lane: i32) -> c_short { return a; }
fn vdupq_laneq_s16(a: c_short, lane: i32) -> c_short { return a; }
fn vdup_lane_s32(a: i32, lane: i32) -> i32 { return a; }
fn vdupq_lane_s32(a: i32, lane: i32) -> i32 { return a; }
fn vdup_laneq_s32(a: i32, lane: i32) -> i32 { return a; }
fn vdupq_laneq_s32(a: i32, lane: i32) -> i32 { return a; }
fn vdup_lane_s64(a: c_longlong, lane: i32) -> c_longlong { return a; }
fn vdupq_lane_s64(a: c_longlong, lane: i32) -> c_longlong { return a; }
fn vdup_laneq_s64(a: c_longlong, lane: i32) -> c_longlong { return a; }
fn vdupq_laneq_s64(a: c_longlong, lane: i32) -> c_longlong { return a; }
fn vdup_lane_u8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdupq_lane_u8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdup_laneq_u8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdupq_laneq_u8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdup_lane_u16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdupq_lane_u16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdup_laneq_u16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdupq_laneq_u16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdup_lane_u32(a: c_uint, lane: i32) -> c_uint { return a; }
fn vdupq_lane_u32(a: c_uint, lane: i32) -> c_uint { return a; }
fn vdup_laneq_u32(a: c_uint, lane: i32) -> c_uint { return a; }
fn vdupq_laneq_u32(a: c_uint, lane: i32) -> c_uint { return a; }
fn vdup_lane_u64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdupq_lane_u64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdup_laneq_u64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdupq_laneq_u64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdup_lane_p64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdupq_lane_p64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdup_laneq_p64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdupq_laneq_p64(a: c_ulonglong, lane: i32) -> c_ulonglong { return a; }
fn vdup_lane_f32(a: f32, lane: i32) -> f32 { return a; }
fn vdupq_lane_f32(a: f32, lane: i32) -> f32 { return a; }
fn vdup_laneq_f32(a: f32, lane: i32) -> f32 { return a; }
fn vdupq_laneq_f32(a: f32, lane: i32) -> f32 { return a; }
fn vdup_lane_p8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdupq_lane_p8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdup_laneq_p8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdupq_laneq_p8(a: c_uchar, lane: i32) -> c_uchar { return a; }
fn vdup_lane_p16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdupq_lane_p16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdup_laneq_p16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdupq_laneq_p16(a: c_ushort, lane: i32) -> c_ushort { return a; }
fn vdup_lane_f64(a: f64, lane: i32) -> f64 { return a; }
fn vdupq_lane_f64(a: f64, lane: i32) -> f64 { return a; }
fn vdup_laneq_f64(a: f64, lane: i32) -> f64 { return a; }
fn vdupq_laneq_f64(a: f64, lane: i32) -> f64 { return a; }

fn test_s8(a8: c_schar, a16: c_schar) -> i32 {
    var r: c_schar = vdup_lane_s8(a8, 0);
    r = vdup_lane_s8(a8, 7);
    r = vdupq_lane_s8(a8, 0);
    r = vdupq_lane_s8(a8, 7);
    r = vdup_laneq_s8(a16, 0);
    r = vdup_laneq_s8(a16, 15);
    r = vdupq_laneq_s8(a16, 0);
    r = vdupq_laneq_s8(a16, 15);
    return r as i32;
}

fn test_s16(a4: c_short, a8: c_short) -> i32 {
    var r: c_short = vdup_lane_s16(a4, 0);
    r = vdup_lane_s16(a4, 3);
    r = vdupq_lane_s16(a4, 0);
    r = vdupq_lane_s16(a4, 3);
    r = vdup_laneq_s16(a8, 0);
    r = vdup_laneq_s16(a8, 7);
    r = vdupq_laneq_s16(a8, 0);
    r = vdupq_laneq_s16(a8, 7);
    return r as i32;
}

fn test_s32(a4: i32, a2: i32) -> i32 {
    var r: i32 = vdup_lane_s32(a2, 0);
    r = vdup_lane_s32(a2, 1);
    r = vdupq_lane_s32(a2, 0);
    r = vdupq_lane_s32(a2, 1);
    r = vdup_laneq_s32(a4, 0);
    r = vdup_laneq_s32(a4, 3);
    r = vdupq_laneq_s32(a4, 0);
    r = vdupq_laneq_s32(a4, 3);
    return r;
}

fn test_s64(a1: c_longlong, a2: c_longlong) -> i32 {
    var r: c_longlong = vdup_lane_s64(a1, 0);
    r = vdupq_lane_s64(a1, 0);
    r = vdup_laneq_s64(a2, 0);
    r = vdup_laneq_s64(a2, 1);
    r = vdupq_laneq_s64(a2, 0);
    r = vdupq_laneq_s64(a2, 1);
    return r as i32;
}

fn test_u8(a8: c_uchar, a16: c_uchar) -> i32 {
    var r: c_uchar = vdup_lane_u8(a8, 0);
    r = vdup_lane_u8(a8, 7);
    r = vdupq_lane_u8(a8, 0);
    r = vdupq_lane_u8(a8, 7);
    r = vdup_laneq_u8(a16, 0);
    r = vdup_laneq_u8(a16, 15);
    r = vdupq_laneq_u8(a16, 0);
    r = vdupq_laneq_u8(a16, 15);
    return r as i32;
}

fn test_u16(a4: c_ushort, a8: c_ushort) -> i32 {
    var r: c_ushort = vdup_lane_u16(a4, 0);
    r = vdup_lane_u16(a4, 3);
    r = vdupq_lane_u16(a4, 0);
    r = vdupq_lane_u16(a4, 3);
    r = vdup_laneq_u16(a8, 0);
    r = vdup_laneq_u16(a8, 7);
    r = vdupq_laneq_u16(a8, 0);
    r = vdupq_laneq_u16(a8, 7);
    return r as i32;
}

fn test_u32(a4: c_uint, a2: c_uint) -> i32 {
    var r: c_uint = vdup_lane_u32(a2, 0);
    r = vdup_lane_u32(a2, 1);
    r = vdupq_lane_u32(a2, 0);
    r = vdupq_lane_u32(a2, 1);
    r = vdup_laneq_u32(a4, 0);
    r = vdup_laneq_u32(a4, 3);
    r = vdupq_laneq_u32(a4, 0);
    r = vdupq_laneq_u32(a4, 3);
    return r as i32;
}

fn test_u64(a1: c_ulonglong, a2: c_ulonglong) -> i32 {
    var r: c_ulonglong = vdup_lane_u64(a1, 0);
    r = vdupq_lane_u64(a1, 0);
    r = vdup_laneq_u64(a2, 0);
    r = vdup_laneq_u64(a2, 1);
    r = vdupq_laneq_u64(a2, 0);
    r = vdupq_laneq_u64(a2, 1);
    return r as i32;
}

fn test_p64(a1: c_ulonglong, a2: c_ulonglong) -> i32 {
    var r: c_ulonglong = vdup_lane_p64(a1, 0);
    r = vdupq_lane_p64(a1, 0);
    r = vdup_laneq_p64(a2, 0);
    r = vdup_laneq_p64(a2, 1);
    r = vdupq_laneq_p64(a2, 0);
    r = vdupq_laneq_p64(a2, 1);
    return r as i32;
}

fn test_f32(a2: f32, a4: f32) -> i32 {
    var r: f32 = vdup_lane_f32(a2, 0);
    r = vdup_lane_f32(a2, 1);
    r = vdupq_lane_f32(a2, 0);
    r = vdupq_lane_f32(a2, 1);
    r = vdup_laneq_f32(a4, 0);
    r = vdup_laneq_f32(a4, 3);
    r = vdupq_laneq_f32(a4, 0);
    r = vdupq_laneq_f32(a4, 3);
    if (r == 1.0) { return 1; }
    return 0;
}

fn test_p8(a16: c_uchar, a8: c_uchar) -> i32 {
    var r: c_uchar = vdup_lane_p8(a8, 0);
    r = vdup_lane_p8(a8, 7);
    r = vdupq_lane_p8(a8, 0);
    r = vdupq_lane_p8(a8, 7);
    r = vdup_laneq_p8(a16, 0);
    r = vdup_laneq_p8(a16, 15);
    r = vdupq_laneq_p8(a16, 0);
    r = vdupq_laneq_p8(a16, 15);
    return r as i32;
}

fn test_p16(a4: c_ushort, a8: c_ushort) -> i32 {
    var r: c_ushort = vdup_lane_p16(a4, 0);
    r = vdup_lane_p16(a4, 3);
    r = vdupq_lane_p16(a4, 0);
    r = vdupq_lane_p16(a4, 3);
    r = vdup_laneq_p16(a8, 0);
    r = vdup_laneq_p16(a8, 7);
    r = vdupq_laneq_p16(a8, 0);
    r = vdupq_laneq_p16(a8, 7);
    return r as i32;
}

fn test_f64(a2: f64, a1: f64) -> i32 {
    var r: f64 = vdup_lane_f64(a1, 0);
    r = vdupq_lane_f64(a1, 0);
    r = vdup_laneq_f64(a2, 0);
    r = vdup_laneq_f64(a2, 1);
    r = vdupq_laneq_f64(a2, 0);
    r = vdupq_laneq_f64(a2, 1);
    if (r == 2.0) { return 2; }
    return 0;
}

fn main() -> i32 {
    var s: i32 = 0;
    s += test_s8(1, 1);
    s += test_s16(1, 1);
    s += test_s32(1, 1);
    s += test_s64(1, 1);
    s += test_u8(1, 1);
    s += test_u16(1, 1);
    s += test_u32(1, 1);
    s += test_u64(1, 1);
    s += test_p64(1, 1);
    s += test_f32(1.0, 1.0);
    s += test_p8(1, 1);
    s += test_p16(1, 1);
    s += test_f64(2.0, 2.0);
    if (s != 14) { return 1; }
    return 0;
}
