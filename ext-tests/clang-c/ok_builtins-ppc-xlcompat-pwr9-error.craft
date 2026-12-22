// source: refs/rust/src/llvm-project/clang/test/Sema/PowerPC/builtins-ppc-xlcompat-pwr9-error.c
// tags: sema powerpc
// review: fixed file-scope values changed `var` -> `const` so the reads no
// longer need `unsafe` (ISS-173 now gates a `var`-global read)
// c-note: upstream is -fsyntax-only -verify -Wall -Werror on powerpc64/
// powerpc64le linux/aix -target-cpu pwr9: every call is an expected error
// (immediate outside its valid range, or __test_data_class with a non-float
// first argument). An ok_ test must check clean, so each builtin becomes a
// stub fn over i32 returning i32, the extern globals ui/ull/ll flatten to
// i32, the float/double operands f/d flatten to i32, and every out-of-range
// immediate is replaced by the low end of its valid range (0 for cmprb/addex,
// 0 for test_data_class), keeping each call site. The __PPC64__ guard is
// dropped (addex kept unconditionally). The type-error call __test_data_class
// (ui, 0) becomes the well-formed (0, 0). main is added for run mode (the C
// test has none) and returns 0 only if no test fn reports a sentinel.
fn __builtin_ppc_cmprb(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }
fn __builtin_ppc_addex(a: i32, b: i32, imm: i32) -> i32 { return a + b + imm; }
fn __builtin_ppc_test_data_class(x: i32, imm: i32) -> i32 { return x + imm; }
fn __test_data_class(x: i32, imm: i32) -> i32 { return x + imm; }
const ui: i32 = 0;
const ull: i32 = 0;
const ll: i32 = 0;
const f: i32 = 0;
const d: i32 = 0;
fn test_builtin_ppc_cmprb() -> i32 {
    var res: i32 = __builtin_ppc_cmprb(0, ui, ui);
    if (res == 9999) { return 1; }
    return 0;
}
fn test_builtin_ppc_addex() -> i32 {
    var res: i32 = __builtin_ppc_addex(ll, ll, 0);
    var res2: i32 = __builtin_ppc_addex(ull, ull, 0);
    if (res == 9999) { return 1; }
    if (res2 == 9999) { return 1; }
    return 0;
}
fn test_builtin_ppc_test_data_class_d() -> i32 {
    var r: i32 = __builtin_ppc_test_data_class(d, 0);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_builtin_ppc_test_data_class_f() -> i32 {
    var r: i32 = __builtin_ppc_test_data_class(f, 0);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_test_data_class_d() -> i32 {
    var r: i32 = __test_data_class(d, 0);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_test_data_class_f() -> i32 {
    var r: i32 = __test_data_class(f, 0);
    if (r == 9999) { return 1; }
    return 0;
}
fn test_test_data_class_type() -> i32 {
    var r: i32 = __test_data_class(0, 0);
    if (r == 9999) { return 1; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_builtin_ppc_cmprb();
    bad += test_builtin_ppc_addex();
    bad += test_builtin_ppc_test_data_class_d();
    bad += test_builtin_ppc_test_data_class_f();
    bad += test_test_data_class_d();
    bad += test_test_data_class_f();
    bad += test_test_data_class_type();
    return bad;
}
