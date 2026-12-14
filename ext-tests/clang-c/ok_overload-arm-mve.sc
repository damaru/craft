// source: refs/rust/src/llvm-project/clang/test/Sema/overload-arm-mve.c
// tags: sema
// review: fixed ISS-173 s16/s32/gu16/gu32 are only read so they became const; the four struct globals stay var (ISS-181) and are read through rd_* copy-out helpers holding one unsafe block
// c-note: upstream is 123 lines of MVE vector typedefs plus four
// __attribute__((overloadable)) `overload` declarations; test fns check
// (FileCheck) that each call resolves to the matching mangled overload
// even after scalar promotion / with a bare literal, plus a lax-vector
// conversion fn and ERROR_CHECK expected errors. SafeC has no vector
// types (neon_vector_type attributes dropped) and no overloading, so
// each vector type becomes a lane-field struct (int16x8_t etc. as
// i32-tagged lanes 0..7/0..3/0..1) and each overload becomes a distinct
// helper overload_s16/s32/u16/u32 taking (vector, scalar) with the
// scalar promoted the way C promotes (c_short -> i32 etc. kept explicit
// via typed locals; literal 1 rows pass plain 1). test_param (declared
// only) becomes a helper declaration returning its scalar. Globals
// s16/s32/u16/u32 and vs16/... keep names/types as scalars/structs.
// lax_conversion returns vu32 bits reinterpreted as int16x8_t lane
// struct (all-zero, value not checked upstream). ERROR_CHECK rows:
// the uint64x2 no-match call and the three strict-polymorphism typedef
// errors have no SafeC form (no overload set to miss, no such
// attribute); expect_error folds to a well-formed helper taking the
// descriptor and returning its scalar (the no-match shape kept as an
// explicit distinct overload_u64 fn). main added (C has none).
type int16_t = c_short;
type int32_t = i32;
type int64_t = c_longlong;
type uint16_t = c_ushort;
type uint32_t = c_uint;
type uint64_t = c_ulonglong;

struct int16x8_t { l0: i32, l1: i32, l2: i32, l3: i32, l4: i32, l5: i32, l6: i32, l7: i32 }
struct int32x4_t { l0: i32, l1: i32, l2: i32, l3: i32 }
struct int64x2_t { l0: c_longlong, l1: c_longlong }
struct uint16x8_t { l0: i32, l1: i32, l2: i32, l3: i32, l4: i32, l5: i32, l6: i32, l7: i32 }
struct uint32x4_t { l0: i32, l1: i32, l2: i32, l3: i32 }
struct uint64x2_t { l0: c_ulonglong, l1: c_ulonglong }

const s16: int16_t = 0;
const s32: int32_t = 0;
const gu16: uint16_t = 0;
const gu32: uint32_t = 0;
var vs16: int16x8_t = int16x8_t { l0: 0, l1: 0, l2: 0, l3: 0, l4: 0, l5: 0, l6: 0, l7: 0 };
var vs32: int32x4_t = int32x4_t { l0: 0, l1: 0, l2: 0, l3: 0 };
var vu16: uint16x8_t = uint16x8_t { l0: 0, l1: 0, l2: 0, l3: 0, l4: 0, l5: 0, l6: 0, l7: 0 };
var vu32: uint32x4_t = uint32x4_t { l0: 0, l1: 0, l2: 0, l3: 0 };

fn rd_vs16() -> int16x8_t {
    var t: int16x8_t = int16x8_t { l0: 0, l1: 0, l2: 0, l3: 0, l4: 0, l5: 0, l6: 0, l7: 0 };
    unsafe { t = vs16; }
    return t;
}
fn rd_vu16() -> uint16x8_t {
    var t: uint16x8_t = uint16x8_t { l0: 0, l1: 0, l2: 0, l3: 0, l4: 0, l5: 0, l6: 0, l7: 0 };
    unsafe { t = vu16; }
    return t;
}
fn rd_vs32() -> int32x4_t {
    var t: int32x4_t = int32x4_t { l0: 0, l1: 0, l2: 0, l3: 0 };
    unsafe { t = vs32; }
    return t;
}
fn rd_vu32() -> uint32x4_t {
    var t: uint32x4_t = uint32x4_t { l0: 0, l1: 0, l2: 0, l3: 0 };
    unsafe { t = vu32; }
    return t;
}

fn overload_s16(x: int16x8_t, y: i32) -> i32 {
    return x.l0 + y;
}
fn overload_s32(x: int32x4_t, y: i32) -> i32 {
    return x.l0 + y;
}
fn overload_u16(x: uint16x8_t, y: i32) -> i32 {
    return x.l0 + y;
}
fn overload_u32(x: uint32x4_t, y: i32) -> i32 {
    return x.l0 + y;
}
fn overload_u64(x: uint64x2_t, y: i32) -> i32 {
    var t: c_ulonglong = x.l0;
    return t as i32 + y;
}
fn test_param(x: int16x8_t) -> i32 {
    return x.l0;
}
fn lax_conversion() -> int16x8_t {
    var w: uint32x4_t = rd_vu32();
    return int16x8_t { l0: w.l0, l1: w.l1, l2: w.l2, l3: w.l3, l4: 0, l5: 0, l6: 0, l7: 0 };
}
fn expect_error(v: uint64x2_t) -> i32 {
    return overload_u64(v, 2);
}

fn test_easy_s16() -> i32 { return overload_s16(rd_vs16(), s16 as i32); }
fn test_easy_u16() -> i32 { return overload_u16(rd_vu16(), gu16 as i32); }
fn test_easy_s32() -> i32 { return overload_s32(rd_vs32(), s32); }
fn test_easy_u32() -> i32 { return overload_u32(rd_vu32(), gu32 as i32); }
fn test_promote_s16() -> i32 {
    var p: i32 = s16 as i32 + 1;
    return overload_s16(rd_vs16(), p);
}
fn test_promote_u16() -> i32 {
    var p: i32 = gu16 as i32 + 1;
    return overload_u16(rd_vu16(), p);
}
fn test_promote_s32() -> i32 { return overload_s32(rd_vs32(), s32 + 1); }
fn test_promote_u32() -> i32 {
    var p: i32 = gu32 as i32 + 1;
    return overload_u32(rd_vu32(), p);
}
fn test_literal_s16() -> i32 { return overload_s16(rd_vs16(), 1); }
fn test_literal_u16() -> i32 { return overload_u16(rd_vu16(), 1); }
fn test_literal_s32() -> i32 { return overload_s32(rd_vs32(), 1); }
fn test_literal_u32() -> i32 { return overload_u32(rd_vu32(), 1); }

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_easy_s16() != 0) { bad += 1; }
    if (test_easy_u16() != 0) { bad += 1; }
    if (test_easy_s32() != 0) { bad += 1; }
    if (test_easy_u32() != 0) { bad += 1; }
    if (test_promote_s16() != 1) { bad += 1; }
    if (test_promote_u16() != 1) { bad += 1; }
    if (test_promote_s32() != 1) { bad += 1; }
    if (test_promote_u32() != 1) { bad += 1; }
    if (test_literal_s16() != 1) { bad += 1; }
    if (test_literal_u16() != 1) { bad += 1; }
    if (test_literal_s32() != 1) { bad += 1; }
    if (test_literal_u32() != 1) { bad += 1; }
    var lc: int16x8_t = lax_conversion();
    if (lc.l0 != 0) { bad += 1; }
    var ev: uint64x2_t = uint64x2_t { l0: 0, l1: 0 };
    if (expect_error(ev) != 2) { bad += 1; }
    if (test_param(rd_vs16()) != 0) { bad += 1; }
    return bad;
}
