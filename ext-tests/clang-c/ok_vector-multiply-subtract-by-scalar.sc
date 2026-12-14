// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/vector-multiply-subtract-by-scalar.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a -verify matrix (144 calls, 5 test fns) over NEON lane/shift intrinsics;
// each group probes lane 0, lane max, -1 and lanes (for shifts: 0, bits-1, -1, bits; right shifts 1..bits).
// SafeC has no NEON vector types and no intrinsics; local/global ptr, most derefs and null to a ptr
// param do not lower, so vector and ptr operands become i32 lane-counts / element-bits descriptors.
// ok_ folds the matrix to in_range style helpers (lane_ok / shift_ok) replaying every upstream
// immediate with its valid range (derived per call), expecting exactly 72 out-of-range probes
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

fn test_vector_multiply_subtract_by_scalar_s16(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_multiply_subtract_by_scalar_s32(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    return bad;
}

fn test_vector_multiply_subtract_by_scalar_u16(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    if (lane_ok(0, 8) != 1) { bad += 1; }
    if (lane_ok(7, 8) != 1) { bad += 1; }
    if (lane_ok(-1, 8) != 0) { bad += 1; }
    if (lane_ok(8, 8) != 0) { bad += 1; }
    return bad;
}

fn test_vector_multiply_subtract_by_scalar_u32(p0: i32, p1: i32, p2: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    acc += p2;
    if (acc == -99999) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    return bad;
}

fn test_vector_multiply_subtract_by_scalar_f32(p0: i32, p1: i32) -> i32 {
    var bad: i32 = 0;
    var acc: i32 = 0;
    acc += p0;
    acc += p1;
    if (acc == -99999) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 2) != 1) { bad += 1; }
    if (lane_ok(1, 2) != 1) { bad += 1; }
    if (lane_ok(-1, 2) != 0) { bad += 1; }
    if (lane_ok(2, 2) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    if (lane_ok(0, 4) != 1) { bad += 1; }
    if (lane_ok(3, 4) != 1) { bad += 1; }
    if (lane_ok(-1, 4) != 0) { bad += 1; }
    if (lane_ok(4, 4) != 0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_vector_multiply_subtract_by_scalar_s16(8, 4, 4) != 0) { bad += 1; }
    if (test_vector_multiply_subtract_by_scalar_s32(2, 4, 2) != 0) { bad += 1; }
    if (test_vector_multiply_subtract_by_scalar_u16(8, 4, 4) != 0) { bad += 1; }
    if (test_vector_multiply_subtract_by_scalar_u32(2, 2, 4) != 0) { bad += 1; }
    if (test_vector_multiply_subtract_by_scalar_f32(4, 2) != 0) { bad += 1; }
    return bad;
}
