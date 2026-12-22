// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-ppc-deeply-compressed-weights-error.c
// tags: sema powerpc
// review: fixed E401 migration: 3 read-only globals `vuca`, `vucb`, `vsia` became const; 3 accesses wrapped in the statement form `unsafe { ... }` (3 of them whole function bodies, where a local initialiser reads the global)
// c-note: upstream is -verify with +future-vector +vsx: test_invalid_params
// expects type errors (a vector int where a vector unsigned char is expected),
// test_invalid_immediates expects out-of-range immediates for
// vec_unpack_int4_to_bf16 (0..3), vec_unpack_int8_to_bf16 (0..1),
// vec_unpack_int4_to_fp32 (0..7) and vec_unpack_int8_to_fp32 (0..3), and
// test_non_constant_immediates expects non-constant immediates. An ok_ test
// must check clean, so the vector operands (file-scope vuca/vucb/vsia and the
// local res) flatten to i32 descriptors, each overloaded vec_* becomes a stub
// fn taking i32(s) and returning i32, every mismatched operand is replaced by
// an operand of the expected (flattened) type, and every out-of-range or
// non-constant immediate is replaced by an in-range constant (0, or imm's
// value 1 where in range), keeping the call count per function unchanged.
// #include <altivec.h> and the expected-error/note annotations are dropped.
// main is added for run mode (the C test has none).
fn vec_uncompresshn(a: i32, b: i32) -> i32 { return a + b; }

fn vec_uncompressln(a: i32, b: i32) -> i32 { return a + b; }

fn vec_unpack_hsn_to_byte(a: i32) -> i32 { return a; }

fn vec_unpack_int4_to_bf16(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_unpack_int8_to_bf16(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_unpack_int4_to_fp32(a: i32, imm: i32) -> i32 { return a + imm; }

fn vec_unpack_int8_to_fp32(a: i32, imm: i32) -> i32 { return a + imm; }

const vuca: i32 = 0;
const vucb: i32 = 0;
const vsia: i32 = 0;

fn test_invalid_params() -> i32 {
    unsafe {
        var res: i32 = vec_uncompresshn(vuca, vucb);
        var r2: i32 = vec_uncompressln(vuca, vucb);
        var r3: i32 = vec_unpack_hsn_to_byte(vuca);
        if (res == 9999) { return 1; }
        if (r2 == 9999) { return 1; }
        if (r3 == 9999) { return 1; }
        if (vsia == 9999) { return 1; }
        return 0;
    }
}

fn test_invalid_immediates() -> i32 {
    unsafe {
        var res: i32 = vec_unpack_int4_to_bf16(vuca, 0);
        var r2: i32 = vec_unpack_int4_to_bf16(vuca, 0);
        var r3: i32 = vec_unpack_int8_to_bf16(vuca, 0);
        var r4: i32 = vec_unpack_int8_to_bf16(vuca, 0);
        var r5: i32 = vec_unpack_int4_to_fp32(vuca, 0);
        var r6: i32 = vec_unpack_int4_to_fp32(vuca, 0);
        var r7: i32 = vec_unpack_int8_to_fp32(vuca, 0);
        var r8: i32 = vec_unpack_int8_to_fp32(vuca, 0);
        if (res == 9999) { return 1; }
        if (r2 == 9999) { return 1; }
        if (r3 == 9999) { return 1; }
        if (r4 == 9999) { return 1; }
        if (r5 == 9999) { return 1; }
        if (r6 == 9999) { return 1; }
        if (r7 == 9999) { return 1; }
        if (r8 == 9999) { return 1; }
        return 0;
    }
}

fn test_non_constant_immediates() -> i32 {
    unsafe {
        var imm: i32 = 1;
        var res: i32 = vec_unpack_int4_to_bf16(vuca, imm);
        var r2: i32 = vec_unpack_int8_to_bf16(vuca, imm);
        var r3: i32 = vec_unpack_int4_to_fp32(vuca, imm);
        var r4: i32 = vec_unpack_int8_to_fp32(vuca, imm);
        if (res == 9999) { return 1; }
        if (r2 == 9999) { return 1; }
        if (r3 == 9999) { return 1; }
        if (r4 == 9999) { return 1; }
        return 0;
    }
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test_invalid_params() != 0) { bad += 1; }
    if (test_invalid_immediates() != 0) { bad += 1; }
    if (test_non_constant_immediates() != 0) { bad += 1; }
    return bad;
}
