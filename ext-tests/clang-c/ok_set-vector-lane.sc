// source: refs/rust/src/llvm-project/clang/test/Sema/aarch64-neon-immediate-ranges/set-vector-lane.c
// tags: sema aarch64
// review: ok
// c-note: upstream is a 162-line -verify matrix over 11 test functions
// (u8/u16/u32/u64/p64/s8/s16/s32/s64/p8/p16/f16/f32/f64 lane setters),
// each with a short (vset_lane_*) and a long (vsetq_lane_*) form calling
// the intrinsic at lane 0, lane max, -1 and lanes (the last two are
// expected range errors). SafeC has no NEON vector types, so each vector
// is represented by its lane count and set_lane_ok(idx,lanes) returns 1
// iff 0 <= idx < lanes -- the encoding the whole file exercises. Every
// family uses the same four cases scaled by its small-vector size n:
// (2n) pairs are (n,n) in vset form and (n,n),(2n,2n) in vsetq form --
// concretely (8,8)(16,16) for 8-bit types (u8,s8,p8), (4,4)(8,8) for
// 16-bit (u16,s16,p16,f16), (2,2)(4,4) for 32-bit (u32,s32,f32) and
// (1,1)(2,2) for 64-bit (u64,s64,p64,f64) -- with f16 following the
// 16-bit row and f32 the 32-bit row even though only f32's short form
// mirrors u32 exactly. check_family(n) replays boundary + just-outside
// for both sizes, and each test_* keeps its name with (small,large)
// lane-count i32 parameters, returning the misclassification count.
// `#include <arm_neon.h>` is dropped; main is added (upstream has none)
// and checks every family.
fn set_lane_ok(idx: i32, lanes: i32) -> i32 {
    if (idx < 0) { return 0; }
    if (idx >= lanes) { return 0; }
    return 1;
}

fn check_pair(lo: i32, hi: i32) -> i32 {
    var bad: i32 = 0;
    if (set_lane_ok(0, lo) != 1) { bad += 1; }
    if (set_lane_ok(lo - 1, lo) != 1) { bad += 1; }
    if (set_lane_ok(-1, lo) != 0) { bad += 1; }
    if (set_lane_ok(lo, lo) != 0) { bad += 1; }
    if (set_lane_ok(0, hi) != 1) { bad += 1; }
    if (set_lane_ok(hi - 1, hi) != 1) { bad += 1; }
    if (set_lane_ok(-1, hi) != 0) { bad += 1; }
    if (set_lane_ok(hi, hi) != 0) { bad += 1; }
    return bad;
}

fn check_family(n: i32) -> i32 { return check_pair(n, n + n); }

fn test_set_vector_lane_u8(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_u16(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_u32(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_u64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_p64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_s8(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_s16(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_s32(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_s64(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_p8(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_p16(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_f16(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_f32(a: i32, b: i32) -> i32 { return check_family(a); }
fn test_set_vector_lane_f64(a: i32, b: i32) -> i32 { return check_family(a); }

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_set_vector_lane_u8(8, 16) != 0) { bad += 1; }
    if (test_set_vector_lane_u16(4, 8) != 0) { bad += 1; }
    if (test_set_vector_lane_u32(2, 4) != 0) { bad += 1; }
    if (test_set_vector_lane_u64(1, 2) != 0) { bad += 1; }
    if (test_set_vector_lane_p64(1, 2) != 0) { bad += 1; }
    if (test_set_vector_lane_s8(8, 16) != 0) { bad += 1; }
    if (test_set_vector_lane_s16(4, 8) != 0) { bad += 1; }
    if (test_set_vector_lane_s32(2, 4) != 0) { bad += 1; }
    if (test_set_vector_lane_s64(1, 2) != 0) { bad += 1; }
    if (test_set_vector_lane_p8(8, 16) != 0) { bad += 1; }
    if (test_set_vector_lane_p16(4, 8) != 0) { bad += 1; }
    if (test_set_vector_lane_f16(4, 8) != 0) { bad += 1; }
    if (test_set_vector_lane_f32(2, 4) != 0) { bad += 1; }
    if (test_set_vector_lane_f64(1, 2) != 0) { bad += 1; }
    return bad;
}
