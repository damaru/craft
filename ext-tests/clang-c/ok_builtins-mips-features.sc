// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-mips-features.c
// tags: sema mips
// review: ok
// c-note: upstream is -fsyntax-only -verify on mips64 with no ASE enabled:
// every call is an expected error ("this builtin requires 'dsp'/'dsp r2'/'msa'
// ASE"). An ok_ test must check clean, so each builtin becomes a stub fn
// returning i32 and the vector typedefs (v4i8/v4q7/v16i8/v16u8) and the void*
// operand flatten to i32 descriptors; the call count per function is
// unchanged. main is added for run mode (the C test has none).
fn __builtin_mips_addu_qb(a: i32, b: i32) -> i32 { return a + b; }

fn __builtin_mips_lwx(p: i32, n: i32) -> i32 { return p + n; }

fn __builtin_mips_absq_s_qb(a: i32) -> i32 { return a; }

fn __builtin_mips_subuh_r_qb(a: i32, b: i32) -> i32 { return a - b; }

fn __builtin_msa_add_a_b(a: i32, b: i32) -> i32 { return a + b; }

fn __builtin_msa_xori_b(a: i32, imm: i32) -> i32 { return a + imm; }

fn dsp() -> i32 {
    var a: i32 = 0;
    var p: i32 = 0;
    var x: i32 = __builtin_mips_addu_qb(a, a);
    var y: i32 = __builtin_mips_lwx(p, 32);
    if (x == 9999) { return 1; }
    if (y == 9999) { return 1; }
    return 0;
}

fn dspr2() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var x: i32 = __builtin_mips_absq_s_qb(b);
    var y: i32 = __builtin_mips_subuh_r_qb(a, a);
    if (x == 9999) { return 1; }
    if (y == 9999) { return 1; }
    return 0;
}

fn msa() -> i32 {
    var a: i32 = 0;
    var b: i32 = 0;
    var x: i32 = __builtin_msa_add_a_b(a, a);
    var y: i32 = __builtin_msa_xori_b(b, 5);
    if (x == 9999) { return 1; }
    if (y == 9999) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dsp() != 0) { bad += 1; }
    if (dspr2() != 0) { bad += 1; }
    if (msa() != 0) { bad += 1; }
    return bad;
}
