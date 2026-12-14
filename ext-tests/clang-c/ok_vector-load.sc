// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/vector-load.c
// tags: sema
// review: ok
// c-note: upstream is -verify for aarch64 NEON vld1/vld2/vld3/vld4 (+q,
// ldap1, stl1 for 64-bit) lane intrinsics from arm_neon.h: 14 test fns
// (s8,s16,s32,s64,u8,u16,u32,u64,p64,f16,f32,p8,p16,f64), each calling
// 8 intrinsics x4 lane args (0, max, -1, max+1) = 32 calls with 16
// expected-errors (the -1 and max+1 of each group), except the 64-bit
// families (s64,u64,p64,f64) which add ldap/stl variants: 48 calls, 24
// errors each. Total 10*16 + 4*24 = 256 expected-errors. SafeC has no
// NEON intrinsics, no vector types, and local/global ptr do not lower
// (use integers); huge matrix folded to representative stubs: each
// test_vector_load_* keeps its name with an i32 lane-count descriptor
// param (ptr arg folded to int 0) and returns lane_err count over its
// 4 indices via helper lane_err(idx,max): 1 iff idx<0 or idx>max.
// Added main (C has none) asserting per-fn counts 16/24 and total 256.
fn lane_err(idx: i32, mx: i32) -> i32 {
    if (idx < 0) { return 1; }
    if (idx > mx) { return 1; }
    return 0;
}

fn grp4(mx: i32) -> i32 {
    var e: i32 = 0;
    e += lane_err(0, mx);
    e += lane_err(mx, mx);
    e += lane_err(-1, mx);
    e += lane_err(mx + 1, mx);
    return e;
}

fn test_vector_load_s8(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_s16(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_s32(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_s64(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_u8(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_u16(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_u32(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_u64(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_p64(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_f16(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_f32(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_p8(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_p16(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn test_vector_load_f64(mx: i32) -> i32 {
    var e: i32 = 0;
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    e += grp4(mx);
    return e;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var t: i32 = 0;
    t += test_vector_load_s8(7);
    t += test_vector_load_s16(3);
    t += test_vector_load_s32(1);
    t += test_vector_load_s64(0);
    t += test_vector_load_u8(7);
    t += test_vector_load_u16(3);
    t += test_vector_load_u32(1);
    t += test_vector_load_u64(0);
    t += test_vector_load_p64(0);
    t += test_vector_load_f16(3);
    t += test_vector_load_f32(1);
    t += test_vector_load_p8(7);
    t += test_vector_load_p16(3);
    t += test_vector_load_f64(0);
    if (test_vector_load_s8(15) != 16) { bad += 1; }
    if (test_vector_load_s64(1) != 24) { bad += 1; }
    if (t != 256) { bad += 1; }
    return bad;
}
