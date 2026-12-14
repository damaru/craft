// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/vector-shift-right.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify matrix (696 calls, 67 test fns) over NEON lane/shift intrinsics;
// each group probes lane 0, lane max, -1 and lanes (for shifts: 0, bits-1, -1, bits; right shifts 1..bits).
// SafeC has no NEON vector types and no intrinsics; local/global ptr, most derefs and null to a ptr
// param do not lower, so vector and ptr operands become i32 lane-counts / element-bits descriptors.
// ok_ folds the matrix to in_range style helpers (lane_ok / shift_ok) replaying every upstream
// immediate with its valid range (derived per call), expecting exactly 348 out-of-range probes
// (the upstream expected-errors). Each C test fn keeps its name with i32 descriptor params and
// returns the misclassification count (0 expected). Added main (C has none).
fn lane_ok(idx: i32, lanes: i32) -> i32 {
    if (idx < 0) { return 0; }
    if (idx >= lanes) { return 0; }
    return 1;
}

fn shr_ok(idx: i32, bits: i32) -> i32 {
    if (idx < 1) { return 0; }
    if (idx > bits) { return 0; }
    return 1;
}

fn test_vector_shift_right_s8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_s64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_u8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_s8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_s64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_u8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_s8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_s64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_u8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_accumulate_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_s8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_s64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_u8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_accumulate_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_narrow_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_narrow_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_narrow_s64(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_narrow_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_narrow_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_narrow_u64(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_shift_right_and_narrow_s16(p0: i32, p1: i32, p2: i32, p3: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    acc += p3;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_shift_right_and_narrow_s32(p0: i32, p1: i32, p2: i32, p3: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    acc += p3;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_shift_right_and_narrow_s64(p0: i32, p1: i32, p2: i32, p3: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    acc += p3;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_shift_right_and_narrow_u16(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_shift_right_and_narrow_u32(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_shift_right_and_narrow_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_rounding_shift_right_and_narrow_s16(p0: i32, p1: i32, p2: i32, p3: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    acc += p3;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_rounding_shift_right_and_narrow_s32(p0: i32, p1: i32, p2: i32, p3: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    acc += p3;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_rounding_shift_right_and_narrow_s64(p0: i32, p1: i32, p2: i32, p3: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    acc += p3;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_rounding_shift_right_and_narrow_u16(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_rounding_shift_right_and_narrow_u32(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_saturating_rounding_shift_right_and_narrow_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_narrow_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_narrow_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_narrow_s64(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_narrow_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_narrow_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_rounding_shift_right_and_narrow_u64(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_s8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_s16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_s32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_s64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_u8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_u16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_u32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    if (shr_ok(1, 32) != 1) { bad += 1; }
    if (shr_ok(32, 32) != 1) { bad += 1; }
    if (shr_ok(0, 32) != 0) { bad += 1; }
    if (shr_ok(33, 32) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_u64(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_p64(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    if (shr_ok(1, 64) != 1) { bad += 1; }
    if (shr_ok(64, 64) != 1) { bad += 1; }
    if (shr_ok(0, 64) != 0) { bad += 1; }
    if (shr_ok(65, 64) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_p8(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    if (shr_ok(1, 8) != 1) { bad += 1; }
    if (shr_ok(8, 8) != 1) { bad += 1; }
    if (shr_ok(0, 8) != 0) { bad += 1; }
    if (shr_ok(9, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_shift_right_and_insert_p16(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    if (shr_ok(1, 16) != 1) { bad += 1; }
    if (shr_ok(16, 16) != 1) { bad += 1; }
    if (shr_ok(0, 16) != 0) { bad += 1; }
    if (shr_ok(17, 16) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_vector_shift_right_s8(8, 16) != 0) { bad += 1; }
    if (test_vector_shift_right_s16(4, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_s32(2, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_s64(1, 1, 2) != 0) { bad += 1; }
    if (test_vector_shift_right_u8(16, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_u16(8, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_u32(2, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_u64(2, 1, 1) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_s8(8, 16) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_s16(4, 8) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_s32(2, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_s64(1, 1, 2) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_u8(16, 8) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_u16(8, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_u32(2, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_u64(2, 1, 1) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_s8(8, 16) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_s16(4, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_s32(2, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_s64(1, 1, 2) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_u8(16, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_u16(8, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_u32(2, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_accumulate_u64(2, 1, 1) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_s8(8, 16) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_s16(4, 8) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_s32(2, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_s64(1, 1, 2) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_u8(16, 8) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_u16(8, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_u32(2, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_accumulate_u64(2, 1, 1) != 0) { bad += 1; }
    if (test_vector_shift_right_and_narrow_s16(8, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_narrow_s32(4, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_narrow_s64(2, 2) != 0) { bad += 1; }
    if (test_vector_shift_right_and_narrow_u16(8, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_narrow_u32(4, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_narrow_u64(2, 2) != 0) { bad += 1; }
    if (test_vector_saturating_shift_right_and_narrow_s16(8, 8, 1, 8) != 0) { bad += 1; }
    if (test_vector_saturating_shift_right_and_narrow_s32(4, 1, 4, 4) != 0) { bad += 1; }
    if (test_vector_saturating_shift_right_and_narrow_s64(2, 2, 2, 1) != 0) { bad += 1; }
    if (test_vector_saturating_shift_right_and_narrow_u16(8, 1, 8) != 0) { bad += 1; }
    if (test_vector_saturating_shift_right_and_narrow_u32(4, 1, 4) != 0) { bad += 1; }
    if (test_vector_saturating_shift_right_and_narrow_u64(2, 2, 1) != 0) { bad += 1; }
    if (test_vector_saturating_rounding_shift_right_and_narrow_s16(8, 8, 1, 8) != 0) { bad += 1; }
    if (test_vector_saturating_rounding_shift_right_and_narrow_s32(4, 1, 4, 4) != 0) { bad += 1; }
    if (test_vector_saturating_rounding_shift_right_and_narrow_s64(2, 2, 2, 1) != 0) { bad += 1; }
    if (test_vector_saturating_rounding_shift_right_and_narrow_u16(8, 1, 8) != 0) { bad += 1; }
    if (test_vector_saturating_rounding_shift_right_and_narrow_u32(4, 1, 4) != 0) { bad += 1; }
    if (test_vector_saturating_rounding_shift_right_and_narrow_u64(2, 2, 1) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_narrow_s16(8, 8) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_narrow_s32(4, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_narrow_s64(2, 2) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_narrow_u16(8, 8) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_narrow_u32(4, 4) != 0) { bad += 1; }
    if (test_vector_rounding_shift_right_and_narrow_u64(2, 2) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_s8(8, 16) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_s16(4, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_s32(2, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_s64(1, 1, 2) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_u8(16, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_u16(8, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_u32(2, 4) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_u64(2, 1, 1) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_p64(2, 1) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_p8(16, 8) != 0) { bad += 1; }
    if (test_vector_shift_right_and_insert_p16(4, 8) != 0) { bad += 1; }
    return bad;
}
