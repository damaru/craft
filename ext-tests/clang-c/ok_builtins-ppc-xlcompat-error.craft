// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-xlcompat-error.c
// tags: sema powerpc
// review: fixed E401 migration: 11 read-only globals `lla`, `llb`, `ia`, ... (+8 more) became const; 2 accesses wrapped in the statement form `unsafe { ... }` (2 of them whole function bodies, where a local initialiser reads the global)
// c-note: upstream is -verify over four triples (linux BE/LE, AIX 64/32):
// every call is an expected error (out-of-range immediate, non-constant
// immediate, non-contiguous mask, or a 64-bit-only builtin on a 32-bit
// target). An ok_ test must check clean, so each XL builtin becomes a stub
// fn with the C argument count, every operand flattens to i32 (pointers do
// not lower, so &a becomes the i32 descriptor 0), every out-of-range or
// non-constant immediate is replaced by an in-range constant, every
// non-contiguous mask by a contiguous one, and the #ifndef __PPC64__
// 64-bit-only functions are kept in their well-formed form (parameters
// kept, &a/&b flattened) as the other branches do. Extern globals become
// item-level vars. Function names and call counts are unchanged. main is
// added and calls every test function (the C test has none).
fn __tdw(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn __tw(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }

fn __builtin_ppc_rldimi(a: c_ulonglong, b: c_ulonglong, sh: i32, m: c_ulonglong) -> c_ulonglong { return a + b + m; }

fn __builtin_ppc_rlwimi(a: i32, b: i32, sh: i32, m: i32) -> i32 { return a + b + m; }

fn __builtin_ppc_rlwnm(a: i32, sh: i32, m: i32) -> i32 { return a + m; }

fn __mtfsb0(a: i32) -> i32 { return a; }

fn __mtfsb1(a: i32) -> i32 { return a; }

fn __mtfsf(a: i32, b: i32) -> i32 { return a + b; }

fn __mtfsfi(a: i32, b: i32) -> i32 { return a + b; }

fn __rdlam(a: c_ulonglong, b: i32, m: c_ulonglong) -> c_ulonglong { return a + m; }

fn __alignx(a: i32, p: i32) -> i32 { return a + p; }

fn __bpermd(a: i32, b: i32) -> i32 { return a + b; }

fn __divde(a: i32, b: i32) -> i32 { return a + b; }

fn __divdeu(a: i32, b: i32) -> i32 { return a + b; }

fn __darn() -> i32 { return 0; }

fn __darn_raw() -> i32 { return 0; }

fn __compare_and_swaplp(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }

fn __fetch_and_addlp(a: i32, b: i32) -> i32 { return a + b; }

fn __fetch_and_andlp(a: i32, b: i32) -> i32 { return a + b; }

fn __fetch_and_orlp(a: i32, b: i32) -> i32 { return a + b; }

fn __fetch_and_swaplp(a: i32, b: i32) -> i32 { return a + b; }

fn __mfspr(a: i32) -> i32 { return a; }

fn __mtspr(a: i32, b: i32) -> i32 { return a + b; }

const lla: i32 = 0;
const llb: i32 = 0;
const ia: i32 = 0;
const ib: i32 = 0;
const ui: i32 = 0;
const ull: i32 = 0;
const cia: i32 = 0;
const ula: i32 = 0;
const usi: i32 = 0;
const d: i32 = 0;
const f: i32 = 0;

fn test_trap() -> i32 {
    unsafe {
        var r1: i32 = __tdw(lla, llb, 1);
        var r2: i32 = __tw(ia, ib, 1);
        return r1 + r2;
    }
}

fn test_builtin_ppc_rldimi() -> i32 {
    var shift: i32 = 7;
    var mask: c_ulonglong = 0xFFFF000000000F00;
    var res: c_ulonglong = __builtin_ppc_rldimi(0, 0, 7, mask);
    res = __builtin_ppc_rldimi(0, 0, 63, mask);
    res = __builtin_ppc_rldimi(0, 0, 63, 0xFFFF000000000F00);
    res = __builtin_ppc_rldimi(0, 0, 0, 0xFFFF000000000000);
    return res as i32;
}

fn test_builtin_ppc_rlwimi() -> i32 {
    var shift: i32 = 7;
    var mask: i32 = 7;
    var ui2: i32 = 0;
    var res: i32 = __builtin_ppc_rlwimi(ui2, ui2, 7, 7);
    res = __builtin_ppc_rlwimi(ui2, ui2, 31, mask);
    res = __builtin_ppc_rlwimi(ui2, ui2, 31, 7);
    return res;
}

fn test_builtin_ppc_rlwnm() -> i32 {
    var mask: i32 = 0x0F0F;
    var ui2: i32 = 0;
    var res: i32 = __builtin_ppc_rlwnm(ui2, 31, mask);
    res = __builtin_ppc_rlwnm(ui2, 31, 0x0F0F);
    return res;
}

fn testMathBuiltin() -> i32 {
    unsafe {
        var r: i32 = __mtfsb0(usi);
        r += __mtfsb0(0);
        r += __mtfsb1(0);
        r += __mtfsb1(0);
        r += __mtfsf(0, usi);
        r += __mtfsf(0, 0);
        r += __mtfsfi(0, 0);
        r += __mtfsfi(0, 0);
        r += __mtfsfi(0, 0);
        r += __mtfsfi(5, 0);
        return r;
    }
}

fn testrdlam(rs: c_ulonglong, shift: i32, not_const: c_ulonglong) -> c_ulonglong {
    var ret: c_ulonglong = __rdlam(rs, shift, not_const);
    return __rdlam(rs, shift, 0xF0) + ret;
}

fn testalignx(pointer: i32, alignment: i32) -> i32 {
    var r: i32 = __alignx(alignment, pointer);
    r += __alignx(1, pointer);
    r += __alignx(1, pointer);
    return r;
}

fn testbpermd(bit_selector: i32, source: i32) -> i32 {
    return __bpermd(bit_selector, source);
}

fn testdivde(dividend: i32, divisor: i32) -> i32 {
    return __divde(dividend, divisor);
}

fn testdivdeu(dividend: i32, divisor: i32) -> i32 {
    return __divdeu(dividend, divisor);
}

fn test_darn() -> i32 {
    return __darn();
}

fn test_darn_raw() -> i32 {
    return __darn_raw();
}

fn test_builtin_ppc_compare_and_swaplp(a: i32, b: i32, c: i32) -> i32 {
    return __compare_and_swaplp(a, b, c);
}

fn test_builtin_ppc_fetch_and_addlp(a: i32, b: i32) -> i32 {
    return __fetch_and_addlp(a, b);
}

fn test_builtin_ppc_fetch_and_andlp(a: i32, b: i32) -> i32 {
    return __fetch_and_andlp(a, b);
}

fn test_builtin_ppc_fetch_and_orlp(a: i32, b: i32) -> i32 {
    return __fetch_and_orlp(a, b);
}

fn test_builtin_ppc_fetch_and_swaplp(a: i32, b: i32) -> i32 {
    return __fetch_and_swaplp(a, b);
}

fn test_mfspr() -> i32 {
    return __mfspr(cia);
}

fn test_mtspr() -> i32 {
    return __mtspr(cia, ula);
}

fn main() -> i32 {
    var r: i32 = test_trap();
    r += test_builtin_ppc_rldimi();
    r += test_builtin_ppc_rlwimi();
    r += test_builtin_ppc_rlwnm();
    r += testMathBuiltin();
    var v1: c_ulonglong = testrdlam(0, 0, 0);
    r += testalignx(1, 1);
    r += testbpermd(0, 0);
    r += testdivde(0, 0);
    r += testdivdeu(0, 0);
    r += test_darn();
    r += test_darn_raw();
    r += test_builtin_ppc_compare_and_swaplp(0, 0, 0);
    test_builtin_ppc_fetch_and_addlp(0, 0);
    test_builtin_ppc_fetch_and_andlp(0, 0);
    test_builtin_ppc_fetch_and_orlp(0, 0);
    test_builtin_ppc_fetch_and_swaplp(0, 0);
    r += test_mfspr();
    r += test_mtspr();
    if (r == 0) { return 1; }
    return 0;
}
