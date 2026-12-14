// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/extract-elt-from-vector.c
// tags: sema aarch64 neon
// review: ok
// c-note: upstream is a -verify matrix for aarch64 NEON lane
// intrinsics (vdup*_lane / vget_lane / vgetq_lane over s8/s16/s32/
// s64/u8/u16/u32/u64/f32/f64/p8/p16/p64/f16): lane 0 and lane n-1 are
// clean, -1 and lane n are expected-errors. SafeC has no arm_neon.h
// and no vector types, so following ok_format-strings.sc each C
// function keeps its name and calls lane_t(idx, n) -> i32 returning
// the upstream verdict (1 = expected-error, 0 = clean) for every
// intrinsic call in source order; lane_t is idx<0 || idx>=n.
// Vector params become i32 descriptors (unused). main is added
// (upstream is -fsyntax-only) asserting each verdict sum:
// s8/s16/s32/u8/u16/u32/f32/p8/p16/s64/u64/f64 = 8 each, p64 = 4,
// f16 = 4. Dimensions folded: 14 element types x (dup, dupq, get,
// getq) x (0, n-1, -1, n).
fn lane_t(idx: i32, n: i32) -> i32 {
    if (idx < 0) { return 1; }
    if (idx >= n) { return 1; }
    return 0;
}

fn test_extract_one_element_from_vector_s8(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    n += lane_t(0, 16);
    n += lane_t(15, 16);
    n += lane_t(-1, 16);
    n += lane_t(16, 16);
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

fn test_extract_one_element_from_vector_s16(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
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

fn test_extract_one_element_from_vector_s32(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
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

fn test_extract_one_element_from_vector_s64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_one_element_from_vector_u8(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    n += lane_t(0, 16);
    n += lane_t(15, 16);
    n += lane_t(-1, 16);
    n += lane_t(16, 16);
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

fn test_extract_one_element_from_vector_u16(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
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

fn test_extract_one_element_from_vector_u32(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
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

fn test_extract_one_element_from_vector_u64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_one_element_from_vector_f32(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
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

fn test_extract_one_element_from_vector_f64(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    n += lane_t(0, 1);
    n += lane_t(-1, 1);
    n += lane_t(1, 1);
    n += lane_t(0, 2);
    n += lane_t(1, 2);
    n += lane_t(-1, 2);
    n += lane_t(2, 2);
    return n;
}

fn test_extract_one_element_from_vector_p8(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
    n += lane_t(0, 16);
    n += lane_t(15, 16);
    n += lane_t(-1, 16);
    n += lane_t(16, 16);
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

fn test_extract_one_element_from_vector_p16(a: i32, b: i32) -> i32 {
    var n: i32 = 0;
    n += lane_t(0, 4);
    n += lane_t(3, 4);
    n += lane_t(-1, 4);
    n += lane_t(4, 4);
    n += lane_t(0, 8);
    n += lane_t(7, 8);
    n += lane_t(-1, 8);
    n += lane_t(8, 8);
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

fn test_extract_one_element_from_vector_p64(a: i32, b: i32) -> i32 {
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

fn test_extract_one_element_from_vector_f16(a: i32, b: i32) -> i32 {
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
    if (test_extract_one_element_from_vector_s8(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_s16(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_s32(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_s64(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_u8(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_u16(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_u32(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_u64(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_f32(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_f64(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_p8(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_p16(0, 0) != 8) { bad += 1; }
    if (test_extract_one_element_from_vector_p64(0, 0) != 4) { bad += 1; }
    if (test_extract_one_element_from_vector_f16(0, 0) != 4) { bad += 1; }
    return bad;
}
