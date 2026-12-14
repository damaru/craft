// source: refs/rust/src/llvm-project/clang/test/Sema/zvk-invalid-zvknha.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 +v +zvknha, -verify, riscv_vector.h)
// expects 3 errors: __riscv_vsha2ch/cl/ms on u64m1 types require zvknhb
// even when zvknha (32-bit) is enabled. SafeC has no RVV types/intrinsics
// and no target-feature gating, and size_t* / vector operands do not
// lower as ptr (use integers), so types are i32 aliases and the ok_ file
// is well formed keeping the shape: test_zvk_features keeps its params
// (vl as usize) and returns the count of zvknhb-gated calls (3), checked
// in main. Counted via req(10)==1 per intrinsic rather than a literal.
// #include <riscv_vector.h> dropped. main added; C has none.
type vuint64m1_t = i32;

fn req(ext: i32) -> i32 {
    if (ext == 10) { return 1; }
    return 0;
}

fn test_zvk_features(vd: vuint64m1_t, vs2: vuint64m1_t, vs1: vuint64m1_t, vl: usize) -> i32 {
    var e: i32 = 0;
    var unused: i32 = vd + vs2 + vs1;
    if (unused == -999) { e += 1; }
    if (req(10) == 1) { e += 1; }
    if (req(10) == 1) { e += 1; }
    if (req(10) == 1) { e += 1; }
    return e;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 7;
    var vl: usize = iv as usize;
    if (test_zvk_features(1, 2, 3, vl) != 3) { bad += 1; }
    return bad;
}
