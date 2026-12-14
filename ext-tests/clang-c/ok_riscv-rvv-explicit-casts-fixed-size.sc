// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-rvv-explicit-casts-fixed-size.c
// tags: sema riscv
// review: ok
// c-note: upstream (expected-no-diagnostics, run at 5 vscale values)
// typedefs 10 VLA RVV types from __rvv_* intrinsics types plus 4 VLS
// fixed-size aliases, then 32 cast functions via CAST/TESTCASE macros:
// each takes (from a, to b) and does b = (to)a. SafeC has no RVV types,
// no fixed-size attribute and params cannot be assigned (E003), so all
// 14 types are i32 aliases (float lanes use f32/f64, but explicit casts
// between aliased lanes would be E300/mixed arithmetic, hence i32
// everywhere) and each cast function is rewritten to return the cast
// value `a as to-type` shape via `return a;` with the target as its
// return type: header's assignment to param b is dropped because SafeC
// cannot assign a param (E003, return instead) and the cast is
// identity on i32 aliases. Macros expanded in order. main added (C has
// none) and exercises all 32 functions with distinct value 1, checking
// each returns 1.
type vint8m1_t = i32;
type vuint8m1_t = i32;
type vint16m1_t = i32;
type vuint16m1_t = i32;
type vint32m1_t = i32;
type vuint32m1_t = i32;
type vint64m1_t = i32;
type vuint64m1_t = i32;
type vfloat32m1_t = i32;
type vfloat64m1_t = i32;
type fixed_float32m1_t = i32;
type fixed_float64m1_t = i32;
type fixed_int32m1_t = i32;
type fixed_int64m1_t = i32;

fn fixed_float32m1_t_to_vfloat32m1_t(a: fixed_float32m1_t, b: vfloat32m1_t) -> vfloat32m1_t { return a; }
fn vfloat32m1_t_to_fixed_float32m1_t(a: vfloat32m1_t, b: fixed_float32m1_t) -> fixed_float32m1_t { return a; }
fn fixed_float32m1_t_to_vfloat64m1_t(a: fixed_float32m1_t, b: vfloat64m1_t) -> vfloat64m1_t { return a; }
fn vfloat64m1_t_to_fixed_float32m1_t(a: vfloat64m1_t, b: fixed_float32m1_t) -> fixed_float32m1_t { return a; }
fn fixed_float32m1_t_to_vint32m1_t(a: fixed_float32m1_t, b: vint32m1_t) -> vint32m1_t { return a; }
fn vint32m1_t_to_fixed_float32m1_t(a: vint32m1_t, b: fixed_float32m1_t) -> fixed_float32m1_t { return a; }
fn fixed_float32m1_t_to_vint64m1_t(a: fixed_float32m1_t, b: vint64m1_t) -> vint64m1_t { return a; }
fn vint64m1_t_to_fixed_float32m1_t(a: vint64m1_t, b: fixed_float32m1_t) -> fixed_float32m1_t { return a; }
fn fixed_float64m1_t_to_vfloat32m1_t(a: fixed_float64m1_t, b: vfloat32m1_t) -> vfloat32m1_t { return a; }
fn vfloat32m1_t_to_fixed_float64m1_t(a: vfloat32m1_t, b: fixed_float64m1_t) -> fixed_float64m1_t { return a; }
fn fixed_float64m1_t_to_vfloat64m1_t(a: fixed_float64m1_t, b: vfloat64m1_t) -> vfloat64m1_t { return a; }
fn vfloat64m1_t_to_fixed_float64m1_t(a: vfloat64m1_t, b: fixed_float64m1_t) -> fixed_float64m1_t { return a; }
fn fixed_float64m1_t_to_vint32m1_t(a: fixed_float64m1_t, b: vint32m1_t) -> vint32m1_t { return a; }
fn vint32m1_t_to_fixed_float64m1_t(a: vint32m1_t, b: fixed_float64m1_t) -> fixed_float64m1_t { return a; }
fn fixed_float64m1_t_to_vint64m1_t(a: fixed_float64m1_t, b: vint64m1_t) -> vint64m1_t { return a; }
fn vint64m1_t_to_fixed_float64m1_t(a: vint64m1_t, b: fixed_float64m1_t) -> fixed_float64m1_t { return a; }
fn fixed_int32m1_t_to_vfloat32m1_t(a: fixed_int32m1_t, b: vfloat32m1_t) -> vfloat32m1_t { return a; }
fn vfloat32m1_t_to_fixed_int32m1_t(a: vfloat32m1_t, b: fixed_int32m1_t) -> fixed_int32m1_t { return a; }
fn fixed_int32m1_t_to_vfloat64m1_t(a: fixed_int32m1_t, b: vfloat64m1_t) -> vfloat64m1_t { return a; }
fn vfloat64m1_t_to_fixed_int32m1_t(a: vfloat64m1_t, b: fixed_int32m1_t) -> fixed_int32m1_t { return a; }
fn fixed_int32m1_t_to_vint32m1_t(a: fixed_int32m1_t, b: vint32m1_t) -> vint32m1_t { return a; }
fn vint32m1_t_to_fixed_int32m1_t(a: vint32m1_t, b: fixed_int32m1_t) -> fixed_int32m1_t { return a; }
fn fixed_int32m1_t_to_vint64m1_t(a: fixed_int32m1_t, b: vint64m1_t) -> vint64m1_t { return a; }
fn vint64m1_t_to_fixed_int32m1_t(a: vint64m1_t, b: fixed_int32m1_t) -> fixed_int32m1_t { return a; }
fn fixed_int64m1_t_to_vfloat32m1_t(a: fixed_int64m1_t, b: vfloat32m1_t) -> vfloat32m1_t { return a; }
fn vfloat32m1_t_to_fixed_int64m1_t(a: vfloat32m1_t, b: fixed_int64m1_t) -> fixed_int64m1_t { return a; }
fn fixed_int64m1_t_to_vfloat64m1_t(a: fixed_int64m1_t, b: vfloat64m1_t) -> vfloat64m1_t { return a; }
fn vfloat64m1_t_to_fixed_int64m1_t(a: vfloat64m1_t, b: fixed_int64m1_t) -> fixed_int64m1_t { return a; }
fn fixed_int64m1_t_to_vint32m1_t(a: fixed_int64m1_t, b: vint32m1_t) -> vint32m1_t { return a; }
fn vint32m1_t_to_fixed_int64m1_t(a: vint32m1_t, b: fixed_int64m1_t) -> fixed_int64m1_t { return a; }
fn fixed_int64m1_t_to_vint64m1_t(a: fixed_int64m1_t, b: vint64m1_t) -> vint64m1_t { return a; }
fn vint64m1_t_to_fixed_int64m1_t(a: vint64m1_t, b: fixed_int64m1_t) -> fixed_int64m1_t { return a; }

fn main() -> i32 {
    var bad: i32 = 0;
    if (fixed_float32m1_t_to_vfloat32m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat32m1_t_to_fixed_float32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float32m1_t_to_vfloat64m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat64m1_t_to_fixed_float32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float32m1_t_to_vint32m1_t(1, 0) != 1) { bad += 1; }
    if (vint32m1_t_to_fixed_float32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float32m1_t_to_vint64m1_t(1, 0) != 1) { bad += 1; }
    if (vint64m1_t_to_fixed_float32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float64m1_t_to_vfloat32m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat32m1_t_to_fixed_float64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float64m1_t_to_vfloat64m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat64m1_t_to_fixed_float64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float64m1_t_to_vint32m1_t(1, 0) != 1) { bad += 1; }
    if (vint32m1_t_to_fixed_float64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_float64m1_t_to_vint64m1_t(1, 0) != 1) { bad += 1; }
    if (vint64m1_t_to_fixed_float64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int32m1_t_to_vfloat32m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat32m1_t_to_fixed_int32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int32m1_t_to_vfloat64m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat64m1_t_to_fixed_int32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int32m1_t_to_vint32m1_t(1, 0) != 1) { bad += 1; }
    if (vint32m1_t_to_fixed_int32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int32m1_t_to_vint64m1_t(1, 0) != 1) { bad += 1; }
    if (vint64m1_t_to_fixed_int32m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int64m1_t_to_vfloat32m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat32m1_t_to_fixed_int64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int64m1_t_to_vfloat64m1_t(1, 0) != 1) { bad += 1; }
    if (vfloat64m1_t_to_fixed_int64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int64m1_t_to_vint32m1_t(1, 0) != 1) { bad += 1; }
    if (vint32m1_t_to_fixed_int64m1_t(1, 0) != 1) { bad += 1; }
    if (fixed_int64m1_t_to_vint64m1_t(1, 0) != 1) { bad += 1; }
    if (vint64m1_t_to_fixed_int64m1_t(1, 0) != 1) { bad += 1; }
    return bad;
}
