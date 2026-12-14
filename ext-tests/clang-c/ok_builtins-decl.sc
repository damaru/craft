// source: refs/rust/src/llvm-project/clang/test/Sema/builtins-decl.c
// tags: sema
// review: fixed main added (the file had no main and never linked)
// c-note: expected-no-diagnostics upstream. The C test only checks that
// redeclaring GCC builtins with their documented signatures is accepted.
// SafeC has no builtins and no bodiless declarations outside a
// compiler-provided unit, so each is a fn with the same signature and a body
// returning its argument-derived value (the crc32 ones return 0, the ffs ones
// return 1 as a stand-in for the first-set-bit index).
fn __builtin_ia32_crc32qi(a: c_uint, b: c_uchar) -> c_uint {
    return 0;
}
fn __builtin_ia32_crc32hi(a: c_uint, b: c_ushort) -> c_uint {
    return 0;
}
fn __builtin_ia32_crc32si(a: c_uint, b: c_uint) -> c_uint {
    return 0;
}
fn __builtin_ffs(x: i32) -> i32 {
    return 1;
}
fn __builtin_ffsl(x: c_long) -> i32 {
    return 1;
}
fn __builtin_ffsll(x: c_longlong) -> i32 {
    return 1;
}

fn main() -> i32 {
    var r: c_uint = 0;
    r += __builtin_ia32_crc32qi(0, 0);
    r += __builtin_ia32_crc32hi(0, 0);
    r += __builtin_ia32_crc32si(0, 0);
    r += __builtin_ffs(0) as c_uint;
    r += __builtin_ffsl(0) as c_uint;
    r += __builtin_ffsll(0) as c_uint;
    if (r != 3) { return 1; }
    return 0;
}
