// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc.c
// tags: sema powerpc
// review: ok
// c-note: upstream is -fsyntax-only -verify under three RUNs selected by
// -DTEST_HTM / -DTEST_CRYPTO / -DTEST_MAXMIN: every call is an expected
// error (HTM immediates outside their ranges, vshasigmaw/vshasigmad
// immediates outside their ranges, and __builtin_ppc_maxfe/minfe/maxfl/
// minfl/maxfs/minfs with mismatched scalar types). An ok_ test must check
// clean, so: the HTM builtins (__builtin_tbegin/tend/tsr/tabortwc/tabortdc/
// tabortwci/tabortdci) become stub fns over i32 with out-of-range immediates
// replaced by 0, keeping all nine call sites; the vector types flatten to
// i32 and W_INIT/D_INIT become plain i32 0, __builtin_crypto_vshasigmaw/
// vshasigmad become stub fns with the error immediates (2, -1, 85, -15)
// replaced by the valid constants from the return lines (1/15 and 0/15);
// the __VSX__ guard is dropped (vshasigmad kept unconditionally); test_maxmin
// keeps its six calls with f32/f64 operands normalised to an i32 descriptor
// (the stub takes i32 so the mismatched-type errors cannot be expressed),
// and the _AIX branch is dropped, keeping the #else scalar forms as the
// shape. The #ifdef TEST_* guards are dropped (all bodies kept). #include
// <altivec.h> is dropped. main is added for run mode (the C test has none).
fn __builtin_tbegin(a: i32) -> i32 { return a; }
fn __builtin_tend(a: i32) -> i32 { return a; }
fn __builtin_tsr(a: i32) -> i32 { return a; }
fn __builtin_tabortwc(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_tabortdc(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_tabortwci(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_tabortdci(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_crypto_vshasigmaw(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_crypto_vshasigmad(a: i32, b: i32, c: i32) -> i32 { return a + b + c; }
fn __builtin_ppc_maxfe(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ppc_minfe(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ppc_maxfl(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ppc_minfl(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ppc_maxfs(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn __builtin_ppc_minfs(a: i32, b: i32, c: i32, d: i32) -> i32 { return a + b + c + d; }
fn test_htm() -> i32 {
    var r: i32 = 0;
    r += __builtin_tbegin(0);
    r += __builtin_tend(0);
    r += __builtin_tsr(0);
    r += __builtin_tabortwc(0, 2, 3);
    r += __builtin_tabortdc(0, 2, 3);
    r += __builtin_tabortwci(0, 2, 0);
    r += __builtin_tabortwci(0, 2, 0);
    r += __builtin_tabortdci(0, 2, 0);
    r += __builtin_tabortdci(0, 2, 0);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_vshasigmaw_or() -> i32 {
    var a: i32 = 0;
    var b: i32 = __builtin_crypto_vshasigmaw(a, 1, 15);
    var c: i32 = __builtin_crypto_vshasigmaw(a, 1, 15);
    var d: i32 = __builtin_crypto_vshasigmaw(a, 1, 15);
    var e: i32 = __builtin_crypto_vshasigmaw(a, 1, 15);
    var r: i32 = __builtin_crypto_vshasigmaw(a, 1, 15);
    if (b == 9999) { return 1; }
    if (c == 9999) { return 1; }
    if (d == 9999) { return 1; }
    if (e == 9999) { return 1; }
    if (r == 9999) { return 1; }
    return 0;
}
fn test_vshasigmad_or() -> i32 {
    var a: i32 = 0;
    var b: i32 = __builtin_crypto_vshasigmad(a, 0, 15);
    var c: i32 = __builtin_crypto_vshasigmad(a, 0, 15);
    var d: i32 = __builtin_crypto_vshasigmad(a, 0, 15);
    var e: i32 = __builtin_crypto_vshasigmad(a, 0, 15);
    var r: i32 = __builtin_crypto_vshasigmad(a, 0, 15);
    if (b == 9999) { return 1; }
    if (c == 9999) { return 1; }
    if (d == 9999) { return 1; }
    if (e == 9999) { return 1; }
    if (r == 9999) { return 1; }
    return 0;
}
fn test_maxmin() -> i32 {
    var x: i32 = 0;
    var r: i32 = 0;
    r += __builtin_ppc_maxfe(x, x, x, x);
    r += __builtin_ppc_minfe(x, x, x, x);
    r += __builtin_ppc_maxfl(x, x, x, x);
    r += __builtin_ppc_minfl(x, x, x, x);
    r += __builtin_ppc_maxfs(x, x, x, x);
    r += __builtin_ppc_minfs(x, x, x, x);
    if (r == 9999) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_htm();
    bad += test_vshasigmaw_or();
    bad += test_vshasigmad_or();
    bad += test_maxmin();
    return bad;
}
