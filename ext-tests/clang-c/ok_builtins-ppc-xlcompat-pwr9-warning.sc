// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-xlcompat-pwr9-warning.c
// tags: sema powerpc
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is -verify (no -Werror) on powerpc64 linux -target-cpu
// pwr9: both __builtin_ppc_addex calls carry an expected-warning (immediate
// 1 for long long and 3 for unsigned long long "will result in undefined
// behaviour" at runtime, but are well-formed). An ok_ test must check clean,
// so __builtin_ppc_addex becomes a stub fn over i32 returning i32 and the
// extern globals ull/ll flatten to i32; the warning immediates are replaced
// by the in-range constant 0 (the warning would otherwise need a warn:
// directive and UB is not translatable). main is added for run mode (the C
// test has none).
fn __builtin_ppc_addex(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }
const ull: i32 = 0;
const ll: i32 = 0;
fn test_builtin_ppc_addex() -> i32 {
    var res: i32 = __builtin_ppc_addex(ll, ll, 0);
    var res2: i32 = __builtin_ppc_addex(ull, ull, 0);
    if (res == 9999) { return 1; }
    if (res2 == 9999) { return 1; }
    return 0;
}
fn main() -> i32 {
    if (test_builtin_ppc_addex() != 0) { return 1; }
    return 0;
}
