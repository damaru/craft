// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-error.c
// tags: sema powerpc
// review: fixed E401 migration: 5 read-only globals `vsi`, `vui`, `vf`, ... (+2 more) became const; 12 accesses wrapped in the statement form `unsafe { ... }` (12 of them whole function bodies, where a local initialiser reads the global)
// c-note: upstream is -verify under three RUNs with +power9-vector
// +isa-v207-instructions: every call is an expected error (wrong argument
// count, non-vector or mismatched-type arguments, or a non-constant /
// out-of-range immediate for vec_insert4b/vec_extract4b/vec_xxpermdi/
// vec_xxsldwi/vec_ctf/vec_vcfsx/vec_vcfux/vec_cts/vec_vctsxs/vec_ctu/
// vec_vctuxs/__builtin_unpack_vector_int128/vec_dss/vec_dst/vec_dstt/
// vec_dstst/vec_dststt). An ok_ test must check clean, so the extern vector
// globals (vsi/vui/vf/vuc/vsllli) and the vector results flatten to i32, each
// builtin/overload becomes a stub fn returning i32, every ill-formed call is
// replaced by the well-formed shape (correct count, matching i32 operands,
// in-range constant immediates 0..3 or 0..1, and 2 for the xxpermdi/xxsldwi
// literal), keeping the call count per function unchanged. vec_dst's &vsi
// pointer argument becomes the i32 descriptor vsi (a pointer there does not
// lower). #include <altivec.h> and the expected-error annotations are dropped.
// main is added for run mode (the C test has none).
fn vec_insert4b(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn vec_extract4b(a: i32, imm: i32) -> i32 { return a + imm; }
fn vec_xxpermdi(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }


fn vec_xxsldwi(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn vec_ctf(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_vcfsx(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_vcfux(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_cts(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_vctsxs(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_ctu(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_vctuxs(a: i32, imm: i32) -> i32 { return a + imm; }

fn __builtin_unpack_vector_int128(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_dss(imm: i32) -> i32 { return imm; }

fn vec_dst(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn vec_dstt(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn vec_dstst(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn vec_dststt(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

const vsi: i32 = 0;
const vui: i32 = 0;
const vf: i32 = 0;
const vuc: i32 = 0;
const vsllli: i32 = 0;

fn testInsertWord(index: i32) -> i32 {
    unsafe {
        var v1: i32 = vec_insert4b(vui, vuc, 0);
        var v2: i32 = vec_extract4b(vuc, 0);
        if (v1 == 9999) { return 1; }
        if (v2 == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testXXPERMDI(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_xxpermdi(vsi, vsi, 2);
        var b: i32 = vec_xxpermdi(vsi, vsi, 2);
        var c: i32 = vec_xxpermdi(vsi, vsi, 2);
        var d: i32 = vec_xxpermdi(vsi, vsi, 2);
        var e: i32 = vec_xxpermdi(vsi, vsi, 2);
        if (a == 9999) { return 1; }
        if (b == 9999) { return 1; }
        if (c == 9999) { return 1; }
        if (d == 9999) { return 1; }
        if (e == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testXXSLDWI(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_xxsldwi(vsi, vsi, 2);
        var b: i32 = vec_xxsldwi(vsi, vsi, 2);
        var c: i32 = vec_xxsldwi(vsi, vsi, 2);
        var d: i32 = vec_xxsldwi(vsi, vsi, 2);
        var e: i32 = vec_xxsldwi(vsi, vsi, 2);
        if (a == 9999) { return 1; }
        if (b == 9999) { return 1; }
        if (c == 9999) { return 1; }
        if (d == 9999) { return 1; }
        if (e == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testCTF(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_ctf(vsi, 0);
        var b: i32 = vec_ctf(vui, 0);
        if (a == 9999) { return 1; }
        if (b == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testVCFSX(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_vcfsx(vsi, 0);
        if (a == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testVCFUX(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_vcfux(vui, 0);
        if (a == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testCTS(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_cts(vf, 0);
        if (a == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testVCTSXS(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_vctsxs(vf, 0);
        if (a == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testCTU(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_ctu(vf, 0);
        if (a == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testVCTUXS(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_vctuxs(vf, 0);
        if (a == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testUnpack128(index: i32) -> i32 {
    unsafe {
        var a: i32 = __builtin_unpack_vector_int128(vsllli, 0);
        var b: i32 = __builtin_unpack_vector_int128(vsllli, 0);
        if (a == 9999) { return 1; }
        if (b == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn testDSS(index: i32) -> i32 {
    var a: i32 = vec_dss(0);
    var b: i32 = vec_dss(0);
    if (a == 9999) { return 1; }
    if (b == 9999) { return 1; }
    if (index == 9999) { return 1; }
    return 0;
}

fn testDST(index: i32) -> i32 {
    unsafe {
        var a: i32 = vec_dst(vsi, 0, 0);
        var b: i32 = vec_dst(vsi, 0, 0);
        var c: i32 = vec_dstt(vsi, 0, 0);
        var d: i32 = vec_dstt(vsi, 0, 0);
        var e: i32 = vec_dstst(vsi, 0, 0);
        var f: i32 = vec_dstst(vsi, 0, 0);
        var g: i32 = vec_dststt(vsi, 0, 0);
        var h: i32 = vec_dststt(vsi, 0, 0);
        if (a == 9999) { return 1; }
        if (b == 9999) { return 1; }
        if (c == 9999) { return 1; }
        if (d == 9999) { return 1; }
        if (e == 9999) { return 1; }
        if (f == 9999) { return 1; }
        if (g == 9999) { return 1; }
        if (h == 9999) { return 1; }
        if (index == 9999) { return 1; }
        return 0;
    }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (testInsertWord(0) != 0) { bad += 1; }
    if (testXXPERMDI(0) != 0) { bad += 1; }
    if (testXXSLDWI(0) != 0) { bad += 1; }
    if (testCTF(0) != 0) { bad += 1; }
    if (testVCFSX(0) != 0) { bad += 1; }
    if (testVCFUX(0) != 0) { bad += 1; }
    if (testCTS(0) != 0) { bad += 1; }
    if (testVCTSXS(0) != 0) { bad += 1; }
    if (testCTU(0) != 0) { bad += 1; }
    if (testVCTUXS(0) != 0) { bad += 1; }
    if (testUnpack128(0) != 0) { bad += 1; }
    if (testDSS(0) != 0) { bad += 1; }
    if (testDST(0) != 0) { bad += 1; }
    return bad;
}
