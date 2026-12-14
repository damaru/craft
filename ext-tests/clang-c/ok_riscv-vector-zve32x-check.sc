// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-vector-zve32x-check.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 no features, -verify) expects 48
// errors: 12 types (__rvv_int8/16/32m1_t, __rvv_int8/16/32m1x2_t,
// __rvv_bool1/2/4/8/16/32_t) each requiring 'zve32x' at return type,
// local decl, (void) use and return stmt (4 per type). SafeC has no RVV
// types and no feature gating, so each type is an i32 alias and each
// function keeps its well-formed shape (local, use, return); the ok_
// file is well formed as instructed and req() encodes the rule as data
// (1 = zve32x-gated) checked for every kind 1..12 in main. Header
// dropped (none included). main added; C has none.
type __rvv_int8m1_t = i32;
type __rvv_int16m1_t = i32;
type __rvv_int32m1_t = i32;
type __rvv_int8m1x2_t = i32;
type __rvv_int16m1x2_t = i32;
type __rvv_int32m1x2_t = i32;
type __rvv_bool1_t = i32;
type __rvv_bool2_t = i32;
type __rvv_bool4_t = i32;
type __rvv_bool8_t = i32;
type __rvv_bool16_t = i32;
type __rvv_bool32_t = i32;

fn req(kind: i32) -> i32 {
    if (kind >= 1 && kind <= 12) { return 1; }
    return 0;
}

fn foo8() -> __rvv_int8m1_t { var x: __rvv_int8m1_t = 0; return x; }
fn foo16() -> __rvv_int16m1_t { var x: __rvv_int16m1_t = 0; return x; }
fn foo32() -> __rvv_int32m1_t { var x: __rvv_int32m1_t = 0; return x; }
fn bar8() -> __rvv_int8m1x2_t { var x: __rvv_int8m1x2_t = 0; return x; }
fn bar16() -> __rvv_int16m1x2_t { var x: __rvv_int16m1x2_t = 0; return x; }
fn bar32() -> __rvv_int32m1x2_t { var x: __rvv_int32m1x2_t = 0; return x; }
fn vbool1() -> __rvv_bool1_t { var x: __rvv_bool1_t = 0; return x; }
fn vbool2() -> __rvv_bool2_t { var x: __rvv_bool2_t = 0; return x; }
fn vbool4() -> __rvv_bool4_t { var x: __rvv_bool4_t = 0; return x; }
fn vbool8() -> __rvv_bool8_t { var x: __rvv_bool8_t = 0; return x; }
fn vbool16() -> __rvv_bool16_t { var x: __rvv_bool16_t = 0; return x; }
fn vbool32() -> __rvv_bool32_t { var x: __rvv_bool32_t = 0; return x; }

fn main() -> i32 {
    var bad: i32 = 0;
    var n: i32 = 0;
    for (var k: i32 = 1; k <= 12; k += 1) {
        if (req(k) == 1) { n += 1; }
    }
    if (n != 12) { bad += 1; }
    if (req(0) != 0) { bad += 1; }
    if (req(13) != 0) { bad += 1; }
    var sum: i32 = foo8() + foo16() + foo32() + bar8() + bar16() + bar32()
        + vbool1() + vbool2() + vbool4() + vbool8() + vbool16() + vbool32();
    if (sum != 0) { bad += 1; }
    return bad;
}
