// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-xlcompat-vec-error.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -fsyntax-only -verify -flax-vector-conversions=none on
// powerpc64 linux/aix -target-cpu pwr8: all four calls carry an
// expected-error (immediate 17 outside [1,16] for __vec_ldrmb/__vec_strmb/
// __builtin_vsx_ldrmb/__builtin_vsx_strmb). An ok_ test must check clean, so
// the vector unsigned char operands and the char* pointer flatten to i32
// descriptors (vector types and ptr parameters do not lower), each builtin
// becomes a stub fn over i32, and the out-of-range immediate 17 is replaced
// by the low end of its valid range (1), keeping each call site. #include
// <altivec.h> is dropped (no SafeC equivalent). main is added for run mode
// (the C test has none).
fn __vec_ldrmb(ptr: i32, imm: i32) -> i32 { return ptr + imm; }
fn __vec_strmb(ptr: i32, imm: i32, data: i32) -> i32 { return ptr + imm + data; }
fn __builtin_vsx_ldrmb(ptr: i32, imm: i32) -> i32 { return ptr + imm; }
fn __builtin_vsx_strmb(ptr: i32, imm: i32, data: i32) -> i32 { return ptr + imm + data; }
fn test_ldrmb(ptr: i32) -> i32 {
    var r: i32 = __vec_ldrmb(ptr, 1);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_strmb(ptr: i32, data: i32) -> i32 {
    var r: i32 = __vec_strmb(ptr, 1, data);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_ldrmbb(ptr: i32) -> i32 {
    var r: i32 = __builtin_vsx_ldrmb(ptr, 1);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_strmbb(ptr: i32, data: i32) -> i32 {
    var r: i32 = __builtin_vsx_strmb(ptr, 1, data);
    if (r == 9999) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_ldrmb(0);
    bad += test_strmb(0, 0);
    bad += test_ldrmbb(0);
    bad += test_strmbb(0, 0);
    return bad;
}
