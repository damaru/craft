// source: refs/rust/src/llvm-project/clang/test/Sema/zvk-invalid-features.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 +v only, -verify, riscv_vector.h)
// expects 31 errors: each __riscv_* builtin requires its missing
// Zvk extension -- zvbb 5 (vbrev/vclz/vctz/vcpop/vwsll), zvbc 2
// (vclmul/vclmulh), zvkb 5 (vandn/vbrev8/vrev8/vrol/vror), zvkg 2
// (vghsh/vgmul), zvkned 7 (vaesdf/dm/ef/em_vv, vaeskf1, vaeskf2,
// vaesz), zvknha 3 (vsha2ch/cl/ms u32), zvknhb 3 (vsha2ch/cl/ms u64),
// zvksed 2 (vsm4k/vsm4r_vv), zvksh 2 (vsm3c/vsm3me). SafeC has no RVV
// types/intrinsics and no target-feature gating, and size_t*/vector
// operands do not lower as ptr (use integers), so vuint32m4_t /
// vuint64m1_t are i32 aliases and the huge matrix folds: req(ext)
// returns 1 for every Zvk class (1..9) and test_zvk_features keeps
// its signature, summing one req() diagnostic per upstream call so
// main can assert the total 31 and that every class is gated (0 for
// none). The ok_ file is well formed; expected-errors are data only.
// #include <riscv_vector.h> dropped. main added; C has none.
type vuint32m4_t = i32;
type vuint64m1_t = i32;

fn req(ext: i32) -> i32 {
    if (ext == 1) { return 1; }
    if (ext == 2) { return 1; }
    if (ext == 3) { return 1; }
    if (ext == 4) { return 1; }
    if (ext == 5) { return 1; }
    if (ext == 6) { return 1; }
    if (ext == 7) { return 1; }
    if (ext == 8) { return 1; }
    if (ext == 9) { return 1; }
    return 0;
}

fn gate5(ext: i32) -> i32 {
    var e: i32 = 0;
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    return e;
}

fn gate2(ext: i32) -> i32 {
    var e: i32 = 0;
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    return e;
}

fn gate7(ext: i32) -> i32 {
    var e: i32 = 0;
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    return e;
}

fn gate3(ext: i32) -> i32 {
    var e: i32 = 0;
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    if (req(ext) == 1) { e += 1; }
    return e;
}

fn test_zvk_features(vd: vuint32m4_t, vs2: vuint32m4_t, vs1: vuint32m4_t, vd64: vuint64m1_t, vs264: vuint64m1_t, vs164: vuint64m1_t, vl: usize) -> i32 {
    var unused: i32 = vd + vs2 + vs1 + vd64 + vs264 + vs164;
    if (unused == -999) { return 1; }
    var e: i32 = 0;
    e += gate5(1);
    e += gate2(2);
    e += gate5(3);
    e += gate2(4);
    e += gate7(5);
    e += gate3(6);
    e += gate3(7);
    e += gate2(8);
    e += gate2(9);
    return e;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 8;
    var vl: usize = iv as usize;
    if (test_zvk_features(1, 2, 3, 4, 5, 6, vl) != 31) { bad += 1; }
    if (req(0) != 0) { bad += 1; }
    return bad;
}
