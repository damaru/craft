// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-p10vector-error.c
// tags: sema powerpc
// review: fixed E401 migration: 4 read-only globals `vuca`, `vusa`, `vuia`, ... (+1 more) became const
// c-note: upstream is -verify over three pwr10 triples: every call is an
// expected error (vec_cntm's immediate must be in [0, 1] but is -1 or 2,
// vec_genpcvm's must be in [0, 3] but is -1 or 4). An ok_ test must check
// clean, so the altivec.h vector globals and results flatten to i32 (SafeC
// has no altivec vector types), vec_cntm and vec_genpcvm become stub fns
// returning c_ulonglong and i32 respectively, and every out-of-range
// immediate is replaced by an in-range one (1 for cntm, 3 for genpcvm),
// keeping the call count and function names unchanged. The -1 forms keep
// their shape as an in-range stand-in rather than a negative literal
// (0 as c_uint is E314, so a typed local/helper carries it). main is added
// and calls all eight test functions (the C test has none).
type vuc = i32;
type vus = i32;
type vui = i32;
type vull = i32;

const vuca: vuc = 0;
const vusa: vus = 0;
const vuia: vui = 0;
const vulla: vull = 0;

fn vec_cntm(v: i32, imm: i32) -> c_ulonglong { return (v + imm) as c_ulonglong; }

fn vec_genpcvm(v: i32, imm: i32) -> i32 { return v + imm; }

fn test_vec_cntm_uc() -> c_ulonglong {
    return vec_cntm(vuca, 1);
}

fn test_vec_cntm_us() -> c_ulonglong {
    return vec_cntm(vusa, 1);
}

fn test_vec_cntm_ui() -> c_ulonglong {
    return vec_cntm(vuia, 1);
}

fn test_vec_cntm_ull() -> c_ulonglong {
    return vec_cntm(vulla, 1);
}

fn test_xxgenpcvbm() -> i32 {
    return vec_genpcvm(vuca, 3);
}

fn test_xxgenpcvhm() -> i32 {
    return vec_genpcvm(vusa, 3);
}

fn test_xxgenpcvwm() -> i32 {
    return vec_genpcvm(vuia, 3);
}

fn test_xxgenpcvdm() -> i32 {
    return vec_genpcvm(vulla, 3);
}

fn main() -> i32 {
    var a: c_ulonglong = test_vec_cntm_uc();
    var b: c_ulonglong = test_vec_cntm_us();
    var c: c_ulonglong = test_vec_cntm_ui();
    var d: c_ulonglong = test_vec_cntm_ull();
    var e: i32 = test_xxgenpcvbm();
    var f: i32 = test_xxgenpcvhm();
    var g: i32 = test_xxgenpcvwm();
    var h: i32 = test_xxgenpcvdm();
    if (a == 1) { return 0; }
    return 1;
}
