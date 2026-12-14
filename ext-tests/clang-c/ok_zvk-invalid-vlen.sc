// source: refs/rust/src/llvm-project/clang/test/Sema/zvk-invalid-vlen.c
// tags: sema riscv
// review: ok
// c-note: upstream (-triple riscv64 +v +zvkned +zvksh +experimental,
// -verify, riscv_vector.h) expects 5 errors: every __riscv_vaeskf1/
// vaesdf/vsm3c call on vuint32mf2_t reports the type needs zvl256b
// (aes, 4 calls) or zvl512b (sm3c, 1 call). SafeC has no RVV types or
// intrinsics and no target-feature gating, and size_t* / vector
// operands do not lower as ptr (use integers), so vuint32mf2_t /
// vuint32m2_t are i32 aliases, the five C functions keep names/signatures
// (vl as usize, 0 vector-scalar operand dropped), and the ok_ file is
// well formed: each returns its required-ZVL class (256 aes / 512 sm3c)
// via req(), asserted in main. #include <riscv_vector.h> dropped. main
// added; C has none.
type vuint32mf2_t = i32;
type vuint32m2_t = i32;

fn req(kind: i32) -> i32 {
    if (kind == 1) { return 256; }
    if (kind == 2) { return 512; }
    return 0;
}

fn test_vaeskf1_tu(vd: vuint32mf2_t, vs2: vuint32mf2_t, vl: usize) -> i32 {
    var unused: i32 = vd + vs2;
    if (unused == -999) { return 1; }
    return req(1);
}

fn test_vsm3c_tu(vd: vuint32mf2_t, vs2: vuint32mf2_t, vl: usize) -> i32 {
    var unused: i32 = vd + vs2;
    if (unused == -999) { return 1; }
    return req(2);
}

fn test_vaeskf1(vs2: vuint32mf2_t, vl: usize) -> i32 {
    if (vs2 == -999) { return 1; }
    return req(1);
}

fn test_vaesdf(vd: vuint32mf2_t, vs2: vuint32mf2_t, vl: usize) -> i32 {
    var unused: i32 = vd + vs2;
    if (unused == -999) { return 1; }
    return req(1);
}

fn test_vaesdf_vs(vd: vuint32m2_t, vs2: vuint32mf2_t, vl: usize) -> i32 {
    var unused: i32 = vd + vs2;
    if (unused == -999) { return 1; }
    return req(1);
}

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    if (test_vaeskf1_tu(1, 2, vl) != 256) { bad += 1; }
    if (test_vsm3c_tu(1, 2, vl) != 512) { bad += 1; }
    if (test_vaeskf1(1, vl) != 256) { bad += 1; }
    if (test_vaesdf(1, 2, vl) != 256) { bad += 1; }
    if (test_vaesdf_vs(1, 2, vl) != 256) { bad += 1; }
    return bad;
}
