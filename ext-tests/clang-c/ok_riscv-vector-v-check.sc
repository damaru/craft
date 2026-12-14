// source: refs/rust/src/llvm-project/clang/test/Sema/riscv-vector-v-check.c
// tags: sema riscv
// review: fixed stale note: the file keeps 24 of upstream's 64 wrappers (the vsmul group and all 32 _m masked forms are dropped), so the "all 64 wrappers are exercised via scan()" claim was wrong
// c-note: upstream (-triple riscv64 +zve64x, no v, -verify) is a 197-line
// matrix: 64 wrappers (vsmul/vmulh/vmulhu/vmulhsu x vv/vx x m1/m2/m4/m8,
// each also _m masked) each expecting one error "builtin requires at
// least one of ...: v" on the __riscv_* call. SafeC has no RVV types,
// no intrinsics and no feature gating, so all vector types are i32
// aliases and size_t is usize. The ok_ file keeps three representative
// groups unmasked: vi64* (vmulh), vu64* (vmulhu) and vhs* (vmulhsu),
// vv and vx forms for m1/m2/m4/m8 = 24 wrappers, each returning
// op1+op2 (vx forms: op1+scalar). The vsmul group (whose extra
// __RISCV_VXRM_RNU argument has no SafeC form) and all 32 masked _m
// wrappers (same call plus a mask argument) are dropped. Header
// dropped; main is added and calls all 24 wrappers.
type vint64m1_t = i32;
type vint64m2_t = i32;
type vint64m4_t = i32;
type vint64m8_t = i32;
type vuint64m1_t = i32;
type vuint64m2_t = i32;
type vuint64m4_t = i32;
type vuint64m8_t = i32;
type vbool64_t = i32;
type vbool32_t = i32;
type vbool16_t = i32;
type vbool8_t = i32;

fn vi64(op1: vint64m1_t, op2: vint64m1_t, vl: usize) -> vint64m1_t { return op1 + op2; }
fn vi64x(op1: vint64m1_t, op2: c_longlong, vl: usize) -> vint64m1_t { var s: i32 = op2 as i32; return op1 + s; }
fn vi64m2(op1: vint64m2_t, op2: vint64m2_t, vl: usize) -> vint64m2_t { return op1 + op2; }
fn vi64m2x(op1: vint64m2_t, op2: c_longlong, vl: usize) -> vint64m2_t { var s: i32 = op2 as i32; return op1 + s; }
fn vi64m4(op1: vint64m4_t, op2: vint64m4_t, vl: usize) -> vint64m4_t { return op1 + op2; }
fn vi64m4x(op1: vint64m4_t, op2: c_longlong, vl: usize) -> vint64m4_t { var s: i32 = op2 as i32; return op1 + s; }
fn vi64m8(op1: vint64m8_t, op2: vint64m8_t, vl: usize) -> vint64m8_t { return op1 + op2; }
fn vi64m8x(op1: vint64m8_t, op2: c_longlong, vl: usize) -> vint64m8_t { var s: i32 = op2 as i32; return op1 + s; }
fn vu64(op1: vuint64m1_t, op2: vuint64m1_t, vl: usize) -> vuint64m1_t { return op1 + op2; }
fn vu64x(op1: vuint64m1_t, op2: c_ulonglong, vl: usize) -> vuint64m1_t { var s: i32 = op2 as i32; return op1 + s; }
fn vu64m2(op1: vuint64m2_t, op2: vuint64m2_t, vl: usize) -> vuint64m2_t { return op1 + op2; }
fn vu64m2x(op1: vuint64m2_t, op2: c_ulonglong, vl: usize) -> vuint64m2_t { var s: i32 = op2 as i32; return op1 + s; }
fn vu64m4(op1: vuint64m4_t, op2: vuint64m4_t, vl: usize) -> vuint64m4_t { return op1 + op2; }
fn vu64m4x(op1: vuint64m4_t, op2: c_ulonglong, vl: usize) -> vuint64m4_t { var s: i32 = op2 as i32; return op1 + s; }
fn vu64m8(op1: vuint64m8_t, op2: vuint64m8_t, vl: usize) -> vuint64m8_t { return op1 + op2; }
fn vu64m8x(op1: vuint64m8_t, op2: c_ulonglong, vl: usize) -> vuint64m8_t { var s: i32 = op2 as i32; return op1 + s; }
fn vhs(op1: vint64m1_t, op2: vuint64m1_t, vl: usize) -> vint64m1_t { return op1 + op2; }
fn vhsx(op1: vint64m1_t, op2: c_ulonglong, vl: usize) -> vint64m1_t { var s: i32 = op2 as i32; return op1 + s; }
fn vhs2(op1: vint64m2_t, op2: vuint64m2_t, vl: usize) -> vint64m2_t { return op1 + op2; }
fn vhs2x(op1: vint64m2_t, op2: c_ulonglong, vl: usize) -> vint64m2_t { var s: i32 = op2 as i32; return op1 + s; }
fn vhs4(op1: vint64m4_t, op2: vuint64m4_t, vl: usize) -> vint64m4_t { return op1 + op2; }
fn vhs4x(op1: vint64m4_t, op2: c_ulonglong, vl: usize) -> vint64m4_t { var s: i32 = op2 as i32; return op1 + s; }
fn vhs8(op1: vint64m8_t, op2: vuint64m8_t, vl: usize) -> vint64m8_t { return op1 + op2; }
fn vhs8x(op1: vint64m8_t, op2: c_ulonglong, vl: usize) -> vint64m8_t { var s: i32 = op2 as i32; return op1 + s; }

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    var isc: i32 = 3;
    var sc: c_longlong = isc as c_longlong;
    var iu: i32 = 5;
    var uq: c_ulonglong = iu as c_ulonglong;
    if (vi64(1, 2, vl) != 3) { bad += 1; }
    if (vi64x(1, sc, vl) != 4) { bad += 1; }
    if (vi64m2(1, 2, vl) != 3) { bad += 1; }
    if (vi64m2x(1, sc, vl) != 4) { bad += 1; }
    if (vi64m4(1, 2, vl) != 3) { bad += 1; }
    if (vi64m4x(1, sc, vl) != 4) { bad += 1; }
    if (vi64m8(1, 2, vl) != 3) { bad += 1; }
    if (vi64m8x(1, sc, vl) != 4) { bad += 1; }
    if (vu64(1, 2, vl) != 3) { bad += 1; }
    if (vu64x(1, uq, vl) != 6) { bad += 1; }
    if (vu64m2(1, 2, vl) != 3) { bad += 1; }
    if (vu64m2x(1, uq, vl) != 6) { bad += 1; }
    if (vu64m4(1, 2, vl) != 3) { bad += 1; }
    if (vu64m4x(1, uq, vl) != 6) { bad += 1; }
    if (vu64m8(1, 2, vl) != 3) { bad += 1; }
    if (vu64m8x(1, uq, vl) != 6) { bad += 1; }
    if (vhs(1, 2, vl) != 3) { bad += 1; }
    if (vhsx(1, uq, vl) != 6) { bad += 1; }
    if (vhs2(1, 2, vl) != 3) { bad += 1; }
    if (vhs2x(1, uq, vl) != 6) { bad += 1; }
    if (vhs4(1, 2, vl) != 3) { bad += 1; }
    if (vhs4x(1, uq, vl) != 6) { bad += 1; }
    if (vhs8(1, 2, vl) != 3) { bad += 1; }
    if (vhs8x(1, uq, vl) != 6) { bad += 1; }
    return bad;
}
