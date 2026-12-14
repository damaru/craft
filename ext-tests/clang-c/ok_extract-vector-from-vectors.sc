// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/extract-vector-from-vectors.c
// tags: sema aarch64 neon
// review: fixed corrected the muddled verdict-sum c-note: every function sums to 4
// c-note: upstream is a -verify matrix for aarch64 NEON vext/vextq
// lane immediates over s8/s16/s32/s64/u8/u16/u32/u64/p64/f32/f64/p8/
// p16: index 0 and n-1 are clean, -1 and index n are expected-errors.
// SafeC has no arm_neon.h and no vector types, so following
// ok_format-strings.sc each C function keeps its name and calls
// lane_t(idx, n) -> i32 returning the upstream verdict (1 =
// expected-error, 0 = clean) for every vext call in source order;
// lane_t is just idx<0 || idx>=n. Vector params become i32
// descriptors (unused). main is added (upstream is -fsyntax-only)
// asserting each function's verdict sum, which is 4 for every element
// type: each function makes 8 calls in two groups (narrow then wide),
// and every group contributes exactly 2 expected-error lanes
// (index -1 and index n), the 1-lane groups only testing 0, -1 and 1.
// Dimensions folded: 13 element types x (vext, vextq) x (0, n-1, -1, n).
fn lane_t(idx: i32, n: i32) -> i32 {
    if (idx < 0) { return 1; }
    if (idx >= n) { return 1; }
    return 0;
}

fn test_extract_vector_from_a_pair_of_vectors_s8(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    n += lane_t(0, 16);
    n += lane_t(15, 16);
    n += lane_t(-1, 16);
    n += lane_t(16, 16);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_s16(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_s32(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_s64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_u8(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    n += lane_t(0, 16);
    n += lane_t(15, 16);
    n += lane_t(-1, 16);
    n += lane_t(16, 16);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_u16(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_u32(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_u64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_p64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_f32(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_f64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_p8(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    n += lane_t(0, 16);
    n += lane_t(15, 16);
    n += lane_t(-1, 16);
    n += lane_t(16, 16);
    return n;
}

fn test_extract_vector_from_a_pair_of_vectors_p16(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_extract_vector_from_a_pair_of_vectors_s8(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_s16(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_s32(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_s64(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_u8(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_u16(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_u32(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_u64(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_p64(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_f32(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_f64(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_p8(0, 0) != 4) { bad += 1; }
    if (test_extract_vector_from_a_pair_of_vectors_p16(0, 0) != 4) { bad += 1; }
    return bad;
}
