// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-rvv-lax-vector-conversions.c
// tags: sema riscv
// review: fixed c-note corrected: the file declares 7 used i32 aliases, not 14
// c-note: upstream runs one file under three -flax-vector-conversions
// modes (none/integer/all) with -verify spellings: RVV fixed-to-VLA
// assignments are errors in all modes, GNU fixed-vector assignments
// are errors only in none mode (allowed under integer/all), and
// m1-to-m2 in not_allowed() errors in all modes. SafeC has no RVV/
// GNU vector types, no lax conversions and no feature gating, so the 7
// types the file uses are i32 aliases and each function keeps both assignments
// fi=si; si=fi in shape (returning the assigned value instead of
// void so main can check it); the ok_ file is well formed as
// instructed and the per-mode expectation is encoded nowhere in code
// beyond the assignment shapes. main added (C has none).
type vint64m1_t = i32;
type vint64m2_t = i32;
type vfloat64m1_t = i32;
type rvv_fixed_float32m1_t = i32;
type rvv_fixed_int32m1_t = i32;
type gnu_fixed_float32m1_t = i32;
type gnu_fixed_int32m1_t = i32;

fn rvv_allowed_with_integer_lax_conversions(fv: i32, sv: i32) -> i32 {
    var fi32: rvv_fixed_int32m1_t = fv;
    var si64: vint64m1_t = sv;
    fi32 = si64;
    si64 = fi32;
    return fi32 + si64;
}
fn rvv_allowed_with_all_lax_conversions(fv: i32, sv: i32) -> i32 {
    var ff32: rvv_fixed_float32m1_t = fv;
    var sf64: vfloat64m1_t = sv;
    ff32 = sf64;
    sf64 = ff32;
    return ff32 + sf64;
}
fn gnu_allowed_with_integer_lax_conversions(fv: i32, sv: i32) -> i32 {
    var fi32: gnu_fixed_int32m1_t = fv;
    var si64: vint64m1_t = sv;
    fi32 = si64;
    si64 = fi32;
    return fi32 + si64;
}
fn gnu_allowed_with_all_lax_conversions(fv: i32, sv: i32) -> i32 {
    var ff32: gnu_fixed_float32m1_t = fv;
    var sf64: vfloat64m1_t = sv;
    ff32 = sf64;
    sf64 = ff32;
    return ff32 + sf64;
}
fn not_allowed(fv: i32, sv: i32) -> i32 {
    var fi32m1: rvv_fixed_int32m1_t = fv;
    var si64m2: vint64m2_t = sv;
    fi32m1 = si64m2;
    si64m2 = fi32m1;
    return fi32m1 + si64m2;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (rvv_allowed_with_integer_lax_conversions(0, 3) != 6) { bad += 1; }
    if (rvv_allowed_with_all_lax_conversions(0, 4) != 8) { bad += 1; }
    if (gnu_allowed_with_integer_lax_conversions(0, 5) != 10) { bad += 1; }
    if (gnu_allowed_with_all_lax_conversions(0, 6) != 12) { bad += 1; }
    if (not_allowed(0, 7) != 14) { bad += 1; }
    return bad;
}
