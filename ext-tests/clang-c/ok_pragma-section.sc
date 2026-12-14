// source: refs/rust/src/llvm-project/clang/test/Sema/pragma-section.c
// tags: sema pragma-section
// review: fixed E401/ISS-173 migration: read-only globals b,c,d,int_my_seg,int_bad_seg,drectve_int became const
// c-note: upstream is a -verify matrix of MS section pragmas
// (const_seg/data_seg/code_seg/bss_seg/section) with malformed spellings
// and section type conflicts between globals and functions (expected
// errors/notes throughout). SafeC has no section pragmas, no __declspec
// allocate and no section attributes, so every pragma and declspec is
// dropped and the declarations are kept well formed in order: const a,
// data b/c, allocate d, int_my_seg, fn_my_seg, int_bad_seg, fn_bad_seg,
// and drectve_fn/drectve_int from the __declspec/__attribute__ tail. An
// ok_ file cannot keep the expected conflicts. main is added for run mode
// (upstream is -fsyntax-only -verify) and checks the kept values.
const a: i32 = 1;

const b: i32 = 1;

const c: i32 = 1;

const d: i32 = 1;

const int_my_seg: i32 = 0;

fn fn_my_seg() -> i32 {
    return 0;
}

const int_bad_seg: i32 = 1;

fn fn_bad_seg() -> i32 {
    return 0;
}

fn drectve_fn() -> i32 {
    return 0;
}

const drectve_int: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (a != 1) { bad += 1; }
    if (b != 1) { bad += 1; }
    if (c != 1) { bad += 1; }
    if (d != 1) { bad += 1; }
    if (int_bad_seg != 1) { bad += 1; }
    if (fn_my_seg() != 0) { bad += 1; }
    if (fn_bad_seg() != 0) { bad += 1; }
    if (drectve_fn() != 0) { bad += 1; }
    return bad;
}
