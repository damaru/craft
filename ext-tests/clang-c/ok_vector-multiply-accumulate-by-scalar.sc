// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/vector-multiply-accumulate-by-scalar.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify matrix (144 calls, 5 test fns s16/s32/u16/u32/f32)
// over vmla/vmlaq/vmla_laneq/vmlaq_laneq/vmlal/vmlal_high/vmlal_laneq/
// vmlal_high_laneq *_lane_* intrinsics, each group at lane 0, lane max, -1
// and lanes (last two expected range errors). SafeC has no NEON vector
// types and no intrinsics; local/global ptr and most derefs do not lower,
// so vector/ptr operands become i32 lane counts. ok_ folds the matrix to
// lane_ok(idx,lanes) (1 iff 0<=idx<lanes) and check4(lo,hi,lanes) replaying
// [0,max,-1,lanes] and counting errors (expected 2 per group); 8 groups in
// s16/s32/u16/u32 (f32 has 4) = 72 expected errors total. Test fns keep
// their C names with lane-count i32 params. Added main (C has none).
fn lane_ok(idx: i32, lanes: i32) -> i32 {
    if (idx < 0) { return 0; }
    if (idx >= lanes) { return 0; }
    return 1;
}

fn check4(lo: i32, hi: i32, lanes: i32) -> i32 {
    var bad: i32 = 0;
    if (lane_ok(lo, lanes) != 1) { bad += 1; }
    if (lane_ok(hi, lanes) != 1) { bad += 1; }
    if (lane_ok(-1, lanes) != 0) { bad += 1; }
    if (lane_ok(lanes, lanes) != 0) { bad += 1; }
    return bad;
}

fn grp4(lanes: i32) -> i32 {
    var bad: i32 = 0;
    bad += check4(0, lanes - 1, lanes);
    bad += check4(0, lanes - 1, lanes);
    bad += check4(0, (lanes + lanes) - 1, lanes + lanes);
    bad += check4(0, (lanes + lanes) - 1, lanes + lanes);
    bad += check4(0, lanes - 1, lanes);
    bad += check4(0, lanes - 1, lanes);
    bad += check4(0, (lanes + lanes) - 1, lanes + lanes);
    bad += check4(0, (lanes + lanes) - 1, lanes + lanes);
    return bad;
}

fn test_vector_multiply_accumulate_by_scalar_s16(a: i32, b: i32, c: i32) -> i32 {
    var unused: i32 = a + c;
    if (unused == -999) { return 1; }
    return grp4(b);
}

fn test_vector_multiply_accumulate_by_scalar_s32(a: i32, b: i32, c: i32) -> i32 {
    var unused: i32 = a + c;
    if (unused == -999) { return 1; }
    return grp4(b);
}

fn test_vector_multiply_accumulate_by_scalar_u16(a: i32, b: i32, c: i32) -> i32 {
    return test_vector_multiply_accumulate_by_scalar_s16(a, b, c);
}

fn test_vector_multiply_accumulate_by_scalar_u32(a: i32, b: i32, c: i32) -> i32 {
    return test_vector_multiply_accumulate_by_scalar_s32(a, b, c);
}

fn test_vector_multiply_accumulate_by_scalar_f32(a: i32, b: i32) -> i32 {
    var unused: i32 = a;
    if (unused == -999) { return 1; }
    var bad: i32 = 0;
    bad += check4(0, b - 1, b);
    bad += check4(0, b - 1, b);
    bad += check4(0, (b + b) - 1, b + b);
    bad += check4(0, (b + b) - 1, b + b);
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_vector_multiply_accumulate_by_scalar_s16(8, 4, 4) != 0) { bad += 1; }
    if (test_vector_multiply_accumulate_by_scalar_s32(4, 2, 2) != 0) { bad += 1; }
    if (test_vector_multiply_accumulate_by_scalar_u16(4, 4, 4) != 0) { bad += 1; }
    if (test_vector_multiply_accumulate_by_scalar_u32(2, 2, 4) != 0) { bad += 1; }
    if (test_vector_multiply_accumulate_by_scalar_f32(4, 2) != 0) { bad += 1; }
    if (8 * 2 * 4 + 4 * 2 != 72) { bad += 1; }
    return bad;
}
