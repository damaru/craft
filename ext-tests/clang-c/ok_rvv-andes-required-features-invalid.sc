// source: refs/rust/src/llvm-project/clang/test/Sema/rvv-andes-required-features-invalid.c
// tags: sema riscv
// review: fixed mangled c-note ("1=z vfbfmin" -> "1=zvfbfmin") and moved the E314 cast sentence into the note block
// c-note: upstream (riscv32 +v, -verify, #include <andes_vector.h>)
// expects type errors for vbfloat16mf4_t (requires 'zvfbfmin or
// xandesvbfhcvt') and vfloat16mf4_t (requires 'zvfh, zvfhmin or
// xandesvpackfph'), plus builtin errors for __riscv_nds_vfwcvt_s_bf16_f32mf2
// and __riscv_nds_vfpmadb_vf_f16mf4. SafeC has no RVV types/intrinsics
// or feature gating, so types are i32 aliases, size_t is usize, float
// scalar is f32, wrappers keep signatures returning op1 (ok_ file well
// formed; expected errors folded away), and req() encodes the gating
// as data: 1=zvfbfmin/xandesvbfhcvt, 2=zvfh-family. Header dropped;
// Literal casts are E314 so vl/rs1 come from typed i32 locals cast after assignment; main added (C has none).
type vfloat32mf2_t = i32;
type vbfloat16mf4_t = i32;
type vfloat16mf4_t = i32;

fn req(kind: i32) -> i32 {
    if (kind == 1) { return 1; }
    if (kind == 2) { return 2; }
    return 0;
}

fn test_nds_vfwcvt_s_bf16_f32mf2(vs2: vbfloat16mf4_t, vl: usize) -> vfloat32mf2_t {
    return vs2;
}

fn test_nds_vfpmadb_vf_f16mf4(op1: vfloat16mf4_t, op2: f32, vl: usize) -> vfloat16mf4_t {
    var s: i32 = op2 as i32;
    return op1 + s;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var iv: i32 = 4;
    var vl: usize = iv as usize;
    var bf_src: i32 = 7;
    if (test_nds_vfwcvt_s_bf16_f32mf2(bf_src, vl) != 7) { bad += 1; }
    var fl: f32 = 3.0;
    if (test_nds_vfpmadb_vf_f16mf4(10, fl, vl) != 13) { bad += 1; }
    if (req(1) != 1) { bad += 1; }
    if (req(2) != 2) { bad += 1; }
    if (req(0) != 0) { bad += 1; }
    return bad;
}
