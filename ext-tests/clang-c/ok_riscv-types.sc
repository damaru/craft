// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-types.c
// tags: sema riscv
// review: ok
// c-note: upstream (-ast-print) exercises 65 sizeless RVV types
// (__rvv_int/float/bool/bfloat16/float8* in bar), then a typedef
// vbool4_t = __rvv_bool4_t with two getter decls and a conditional
// in func1. SafeC has no RVV types, so every __rvv_* type is an i32
// alias and bar's 65 uninitialised locals become zero-initialised
// vars (counted in main via their indices) whose uses are folded
// away; get_rvv_bool4/get_vbool4_t become plain fns returning 0 and
// func1 keeps its ternary shape via if/else on sel. main added (C
// has none): it re-declares all 65 locals in bar() (called once) and
// checks func1 both ways.
type __rvv_int64m1_t = i32;
type __rvv_float64m1_t = i32;
type __rvv_int64m2_t = i32;
type __rvv_float64m2_t = i32;
type __rvv_int64m4_t = i32;
type __rvv_float64m4_t = i32;
type __rvv_int64m8_t = i32;
type __rvv_float64m8_t = i32;
type __rvv_int32m1_t = i32;
type __rvv_float32m1_t = i32;
type __rvv_int32m2_t = i32;
type __rvv_float32m2_t = i32;
type __rvv_int32m4_t = i32;
type __rvv_float32m4_t = i32;
type __rvv_int32m8_t = i32;
type __rvv_float32m8_t = i32;
type __rvv_int16m1_t = i32;
type __rvv_float16m1_t = i32;
type __rvv_int16m2_t = i32;
type __rvv_float16m2_t = i32;
type __rvv_int16m4_t = i32;
type __rvv_float16m4_t = i32;
type __rvv_int16m8_t = i32;
type __rvv_float16m8_t = i32;
type __rvv_int8m1_t = i32;
type __rvv_int8m2_t = i32;
type __rvv_int8m4_t = i32;
type __rvv_int8m8_t = i32;
type __rvv_bool64_t = i32;
type __rvv_bool32_t = i32;
type __rvv_bool16_t = i32;
type __rvv_bool8_t = i32;
type __rvv_int32mf2_t = i32;
type __rvv_float32mf2_t = i32;
type __rvv_int16mf4_t = i32;
type __rvv_float16mf4_t = i32;
type __rvv_int16mf2_t = i32;
type __rvv_float16mf2_t = i32;
type __rvv_int8mf8_t = i32;
type __rvv_int8mf4_t = i32;
type __rvv_int8mf2_t = i32;
type __rvv_int32m1x2_t = i32;
type __rvv_bfloat16m1_t = i32;
type __rvv_bfloat16m2_t = i32;
type __rvv_bfloat16m4_t = i32;
type __rvv_bfloat16m8_t = i32;
type __rvv_bfloat16mf4_t = i32;
type __rvv_bfloat16mf2_t = i32;
type __rvv_float8e4m3mf8_t = i32;
type __rvv_float8e4m3mf4_t = i32;
type __rvv_float8e4m3mf2_t = i32;
type __rvv_float8e4m3m1_t = i32;
type __rvv_float8e4m3m2_t = i32;
type __rvv_float8e4m3m4_t = i32;
type __rvv_float8e4m3m8_t = i32;
type __rvv_float8e5m2mf8_t = i32;
type __rvv_float8e5m2mf4_t = i32;
type __rvv_float8e5m2mf2_t = i32;
type __rvv_float8e5m2m1_t = i32;
type __rvv_float8e5m2m2_t = i32;
type __rvv_float8e5m2m4_t = i32;
type __rvv_float8e5m2m8_t = i32;
type __rvv_bool4_t = i32;
type vbool4_t = __rvv_bool4_t;

fn get_rvv_bool4() -> __rvv_bool4_t { return 0; }
fn get_vbool4_t() -> vbool4_t { return 0; }

fn bar() -> i32 {
    var x0: __rvv_int64m1_t = 0;
    var x1: __rvv_float64m1_t = 0;
    var x2: __rvv_int64m2_t = 0;
    var x3: __rvv_float64m2_t = 0;
    var x4: __rvv_int64m4_t = 0;
    var x5: __rvv_float64m4_t = 0;
    var x6: __rvv_int64m8_t = 0;
    var x7: __rvv_float64m8_t = 0;
    var x8: __rvv_int32m1_t = 0;
    var x9: __rvv_float32m1_t = 0;
    var x10: __rvv_int32m2_t = 0;
    var x11: __rvv_float32m2_t = 0;
    var x12: __rvv_int32m4_t = 0;
    var x13: __rvv_float32m4_t = 0;
    var x14: __rvv_int32m8_t = 0;
    var x15: __rvv_float32m8_t = 0;
    var x16: __rvv_int16m1_t = 0;
    var x17: __rvv_float16m1_t = 0;
    var x18: __rvv_int16m2_t = 0;
    var x19: __rvv_float16m2_t = 0;
    var x20: __rvv_int16m4_t = 0;
    var x21: __rvv_float16m4_t = 0;
    var x22: __rvv_int16m8_t = 0;
    var x23: __rvv_float16m8_t = 0;
    var x24: __rvv_int8m1_t = 0;
    var x25: __rvv_int8m2_t = 0;
    var x26: __rvv_int8m4_t = 0;
    var x27: __rvv_int8m8_t = 0;
    var x28: __rvv_bool64_t = 0;
    var x29: __rvv_bool32_t = 0;
    var x30: __rvv_bool16_t = 0;
    var x31: __rvv_bool8_t = 0;
    var x32: __rvv_bool8_t = 0;
    var x33: __rvv_bool8_t = 0;
    var x34: __rvv_bool8_t = 0;
    var x35: __rvv_int32mf2_t = 0;
    var x36: __rvv_float32mf2_t = 0;
    var x37: __rvv_int16mf4_t = 0;
    var x38: __rvv_float16mf4_t = 0;
    var x39: __rvv_int16mf2_t = 0;
    var x40: __rvv_float16mf2_t = 0;
    var x41: __rvv_int8mf8_t = 0;
    var x42: __rvv_int8mf4_t = 0;
    var x43: __rvv_int8mf2_t = 0;
    var x44: __rvv_int32m1x2_t = 0;
    var x45: __rvv_bfloat16m1_t = 0;
    var x46: __rvv_bfloat16m2_t = 0;
    var x47: __rvv_bfloat16m4_t = 0;
    var x48: __rvv_bfloat16m8_t = 0;
    var x49: __rvv_bfloat16mf4_t = 0;
    var x50: __rvv_bfloat16mf2_t = 0;
    var x51: __rvv_float8e4m3mf8_t = 0;
    var x52: __rvv_float8e4m3mf4_t = 0;
    var x53: __rvv_float8e4m3mf2_t = 0;
    var x54: __rvv_float8e4m3m1_t = 0;
    var x55: __rvv_float8e4m3m2_t = 0;
    var x56: __rvv_float8e4m3m4_t = 0;
    var x57: __rvv_float8e4m3m8_t = 0;
    var x58: __rvv_float8e5m2mf8_t = 0;
    var x59: __rvv_float8e5m2mf4_t = 0;
    var x60: __rvv_float8e5m2mf2_t = 0;
    var x61: __rvv_float8e5m2m1_t = 0;
    var x62: __rvv_float8e5m2m2_t = 0;
    var x63: __rvv_float8e5m2m4_t = 0;
    var x64: __rvv_float8e5m2m8_t = 0;
    return x0 + x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8 + x9 + x10 + x11
        + x12 + x13 + x14 + x15 + x16 + x17 + x18 + x19 + x20 + x21 + x22
        + x23 + x24 + x25 + x26 + x27 + x28 + x29 + x30 + x31 + x32 + x33
        + x34 + x35 + x36 + x37 + x38 + x39 + x40 + x41 + x42 + x43 + x44
        + x45 + x46 + x47 + x48 + x49 + x50 + x51 + x52 + x53 + x54 + x55
        + x56 + x57 + x58 + x59 + x60 + x61 + x62 + x63 + x64;
}

fn func1(sel: i32) -> i32 {
    var t0: vbool4_t = 0;
    if (sel != 0) { t0 = get_rvv_bool4() as vbool4_t; } else { t0 = get_vbool4_t() as vbool4_t; }
    return t0 as i32;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (bar() != 0) { bad += 1; }
    if (func1(0) != 0) { bad += 1; }
    if (func1(1) != 0) { bad += 1; }
    if (get_rvv_bool4() != 0) { bad += 1; }
    if (get_vbool4_t() != 0) { bad += 1; }
    return bad;
}
