// source: refs/rust/src/llvm-project/clang/test/Sema/zvk-target-attributes.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 -target-feature +zvknha,
// -fsyntax-only -verify, riscv_vector.h) is a positive test
// (expected-no-diagnostics): each function carries a target attribute
// enabling just enough for its Zvk intrinsic, so
// test_zvk_features (arch=+zvl128b) may call __riscv_vsha2ch_vv_u32m1
// and testcase1..4 (arch=+v,+zvkn / +zvknc / +zvkned / +zvkng)
// may each call __riscv_vaesz_vs_u32m1_u32m4. SafeC has no RVV
// types/intrinsics and no target-feature gating, and size_t/vector
// operands do not lower as ptr (use integers), so vuint32m1_t /
// vuint32m4_t are i32 aliases, the two intrinsics are plain stubs
// (vaesz stub returns pt+rk), and the five per-function target
// classes are encoded as allowed(kind): 0=zvknha/zvl128b (vsha2ch),
// 1=zvkn, 2=zvknc, 3=zvkned, 4=zvkng (vaesz in testcase1..4) --
// every class returns 1, keeping the ok_ file well formed with the
// upstream signatures/names and the intrinsic call guarded by
// allowed(), matching the no-diagnostics outcome. #include
// <riscv_vector.h> dropped. main added; C has none (-fsyntax-only).
type vuint32m1_t = i32;
type vuint32m4_t = i32;

fn allowed(kind: i32) -> i32 {
    if (kind == 0) { return 1; }
    if (kind == 1) { return 1; }
    if (kind == 2) { return 1; }
    if (kind == 3) { return 1; }
    if (kind == 4) { return 1; }
    return 0;
}

fn __riscv_vsha2ch_vv_u32m1(vd: vuint32m1_t, vs2: vuint32m1_t, vs1: vuint32m1_t, vl: usize) -> void {
    var unused: i32 = vd + vs2 + vs1;
    var uvl: usize = vl;
    if (unused == -999) { return; }
    if (uvl == 999) { return; }
}

fn __riscv_vaesz_vs_u32m1_u32m4(pt: vuint32m4_t, rk: vuint32m1_t, vl: usize) -> vuint32m4_t {
    var unused: usize = vl;
    if (unused == 999) { return 0; }
    return pt + rk;
}

fn test_zvk_features(vd: vuint32m1_t, vs2: vuint32m1_t, vs1: vuint32m1_t, vl: usize) -> void {
    if (allowed(0) == 1) { __riscv_vsha2ch_vv_u32m1(vd, vs2, vs1, vl); }
}

fn testcase1(pt: vuint32m4_t, rk: vuint32m1_t, vl: usize) -> vuint32m4_t {
    if (allowed(1) == 1) { return __riscv_vaesz_vs_u32m1_u32m4(pt, rk, vl); }
    return 0;
}

fn testcase2(pt: vuint32m4_t, rk: vuint32m1_t, vl: usize) -> vuint32m4_t {
    if (allowed(2) == 1) { return __riscv_vaesz_vs_u32m1_u32m4(pt, rk, vl); }
    return 0;
}

fn testcase3(pt: vuint32m4_t, rk: vuint32m1_t, vl: usize) -> vuint32m4_t {
    if (allowed(3) == 1) { return __riscv_vaesz_vs_u32m1_u32m4(pt, rk, vl); }
    return 0;
}

fn testcase4(pt: vuint32m4_t, rk: vuint32m1_t, vl: usize) -> vuint32m4_t {
    if (allowed(4) == 1) { return __riscv_vaesz_vs_u32m1_u32m4(pt, rk, vl); }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    if (allowed(0) != 1) { bad += 1; }
    if (allowed(1) != 1) { bad += 1; }
    if (allowed(2) != 1) { bad += 1; }
    if (allowed(3) != 1) { bad += 1; }
    if (allowed(4) != 1) { bad += 1; }
    if (allowed(5) != 0) { bad += 1; }
    test_zvk_features(1, 2, 3, vl);
    if (testcase1(10, 1, vl) != 11) { bad += 1; }
    if (testcase2(10, 2, vl) != 12) { bad += 1; }
    if (testcase3(10, 3, vl) != 13) { bad += 1; }
    if (testcase4(10, 4, vl) != 14) { bad += 1; }
    return bad;
}
