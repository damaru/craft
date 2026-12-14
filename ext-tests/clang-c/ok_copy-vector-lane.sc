// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/copy-vector-lane.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a 497-line -verify matrix over 13 test functions
// (s8/s16/s32/s64/u8/u16/u32/u64/p16/p8/p64/f32/f64), each calling
// vcopy_lane/vcopyq_lane/vcopy_laneq/vcopyq_laneq at lane 0, lane max,
// -1 and lanes (the last two are expected range errors for both the
// destination and source lane arguments). SafeC has no NEON vector types,
// so each vector is represented by its lane count and a stub
// lane_ok(idx,lanes) returns 1 iff 0 <= idx < lanes. Every family uses the
// same four (dst,src) lane pairs scaled by its small-vector size n:
// (2n,2n) is not used; the pairs are (n,n), (2n,n), (n,2n) in
// vcopyq_laneq form (2n,2n) -- concretely (8,8)(16,8)(8,16)(16,16) for
// 8-bit, (4,4)(8,4)(4,8)(8,8) for 16-bit, (2,2)(4,2)(2,4)(4,4) for 32-bit
// and (1,1)(2,1)(1,2)(2,2) for 64-bit, with p8/p16/f32 matching the 8/16/32
// rows. check_family(n) replays the boundary calls for all four pairs and
// counts misclassifications (0 expected); the 13 test_* functions keep
// their names with (small,large) lane-count i32 parameters and return that
// count. main is added (C test has none) and checks every family.
fn lane_ok(idx: i32, lanes: i32) -> i32 {
    if (idx < 0) { return 0; }
    if (idx >= lanes) { return 0; }
    return 1;
}

fn check_pair(dst: i32, src: i32) -> i32 {
    var bad: i32 = 0;
    if (lane_ok(0, dst) != 1) { bad += 1; }
    if (lane_ok(dst - 1, dst) != 1) { bad += 1; }
    if (lane_ok(-1, dst) != 0) { bad += 1; }
    if (lane_ok(dst, dst) != 0) { bad += 1; }
    if (lane_ok(0, src) != 1) { bad += 1; }
    if (lane_ok(src - 1, src) != 1) { bad += 1; }
    if (lane_ok(-1, src) != 0) { bad += 1; }
    if (lane_ok(src, src) != 0) { bad += 1; }
    return bad;
}

fn check_family(n: i32) -> i32 {
    var bad: i32 = 0;
    bad += check_pair(n, n);
    bad += check_pair(n + n, n);
    bad += check_pair(n, n + n);
    bad += check_pair(n + n, n + n);
    return bad;
}

fn test_copy_vector_lane_s8(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_s16(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_s32(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_s64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_u8(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_u16(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_u32(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_u64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_p64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_f32(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_f64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_p8(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_copy_vector_lane_p16(a: i32, b: i32) -> i32 { return check_family(a); }

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_copy_vector_lane_s8(8, 16) != 0) { bad += 1; }
    if (test_copy_vector_lane_s16(4, 8) != 0) { bad += 1; }
    if (test_copy_vector_lane_s32(2, 4) != 0) { bad += 1; }
    if (test_copy_vector_lane_s64(1, 2) != 0) { bad += 1; }
    if (test_copy_vector_lane_u8(8, 16) != 0) { bad += 1; }
    if (test_copy_vector_lane_u16(4, 8) != 0) { bad += 1; }
    if (test_copy_vector_lane_u32(2, 4) != 0) { bad += 1; }
    if (test_copy_vector_lane_u64(1, 2) != 0) { bad += 1; }
    if (test_copy_vector_lane_p64(1, 2) != 0) { bad += 1; }
    if (test_copy_vector_lane_f32(2, 4) != 0) { bad += 1; }
    if (test_copy_vector_lane_f64(1, 2) != 0) { bad += 1; }
    if (test_copy_vector_lane_p8(8, 16) != 0) { bad += 1; }
    if (test_copy_vector_lane_p16(4, 8) != 0) { bad += 1; }
    return bad;
}
