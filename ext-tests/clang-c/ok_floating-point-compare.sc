// source: refs/rust/src/llvm-project/clang/test/Sema/floating-point-compare.c
// tags: sema c23
// review: fixed the tautological_* family returns the real comparison instead of a constant `1`
// c-note: upstream is -fsyntax-only -Wfloat-equal -verify with no main.
// SafeC has no float-equal warning, so every function keeps its C name,
// parameter type and comparison shape (returning i32 0/1 instead of C
// _Bool), and main is added asserting the value each comparison produces.
// long double has no SafeC type: the long-double function keeps an f64
// parameter. __builtin_inf() becomes a stub builtin_inf() -> f32 returning
// 1.0, so f5 is only exercised on a non-equal input. CST 0.3 becomes the fn
// cst() because an item `const` with a float initialiser is E603 (ISS-184);
// `0.3 as f32` is E314 (ISS-170), so the downcast case uses a local f32.
fn builtin_inf() -> f32 { return 1.0; }

fn cst() -> f32 { return 0.3; }

fn f1(x: f32, y: f32) -> i32 {
    if (x == y) { return 1; }
    return 0;
}

fn f2(x: f32, y: f32) -> i32 {
    if (x != y) { return 1; }
    return 0;
}

fn f3(x: f32) -> i32 {
    if (x == x) { return 1; }
    return 0;
}

fn f4(x: f32) -> i32 {
    if (x == 0.0) { return 1; }
    return 0;
}

fn f5(x: f32) -> i32 {
    if (x == builtin_inf()) { return 1; }
    return 0;
}

fn tautological_FP_compare(x: f32) -> i32 {
    if (x == 3.14159) { return 1; }
    return 0;
}

fn tautological_FP_compare_inverse(x: f32) -> i32 {
    if (x != 3.14159) { return 1; }
    return 0;
}

fn not_tautological_FP_compare(f: f64) -> i32 {
    if (f == 0.1) { return 1; }
    return 0;
}

fn tautological_FP_compare_commute(f: f32) -> i32 {
    if (0.3 == f) { return 1; }
    return 0;
}

fn tautological_FP_compare_commute_inverse(f: f32) -> i32 {
    if (0.3 != f) { return 1; }
    return 0;
}

fn tautological_FP_compare_explicit_upcast(f: f32) -> i32 {
    if (0.3 == (f as f64)) { return 1; }
    return 0;
}

fn tautological_FP_compare_explicit_downcast(d: f64) -> i32 {
    var c: f32 = 0.3;
    if (c == (d as f32)) { return 1; }
    return 0;
}

fn tautological_FP_compare_ignore_parens(f: f32) -> i32 {
    if (f == 0.3) { return 1; }
    return 0;
}

fn tautological_FP_compare_macro(f: f32) -> i32 {
    if (f == cst()) { return 1; }
    return 0;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (f1(1.0, 1.0) != 1) { bad += 1; }
    if (f1(1.0, 2.0) != 0) { bad += 1; }
    if (f2(1.0, 2.0) != 1) { bad += 1; }
    if (f2(1.0, 1.0) != 0) { bad += 1; }
    if (f3(1.0) != 1) { bad += 1; }
    if (f4(0.0) != 1) { bad += 1; }
    if (f4(1.0) != 0) { bad += 1; }
    if (f5(2.0) != 0) { bad += 1; }
    if (tautological_FP_compare(3.14159) != 1) { bad += 1; }
    if (tautological_FP_compare(0.0) != 0) { bad += 1; }
    if (tautological_FP_compare_inverse(0.0) != 1) { bad += 1; }
    if (tautological_FP_compare_inverse(3.14159) != 0) { bad += 1; }
    if (not_tautological_FP_compare(0.1) != 1) { bad += 1; }
    if (tautological_FP_compare_commute(0.3) != 1) { bad += 1; }
    if (tautological_FP_compare_commute_inverse(0.0) != 1) { bad += 1; }
    // the C warning says this comparison is always false: double 0.3 is not
    // the value a float 0.3 upcast to double has.
    if (tautological_FP_compare_explicit_upcast(0.3) != 0) { bad += 1; }
    if (tautological_FP_compare_explicit_downcast(0.3) != 1) { bad += 1; }
    if (tautological_FP_compare_ignore_parens(0.3) != 1) { bad += 1; }
    if (tautological_FP_compare_macro(0.3) != 1) { bad += 1; }
    return bad;
}
