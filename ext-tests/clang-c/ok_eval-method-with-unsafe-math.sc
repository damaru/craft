// source: refs/rust/src/llvm-project/clang/test/Sema/eval-method-with-unsafe-math.c
// tags: sema floating-point
// review: fixed added main so the file links and all eight fp functions are exercised
// c-note: expected-no-diagnostics upstream (the pragmas are checked for
// interaction with compiler options by FileCheck, not by -verify). SafeC has
// no #pragma clang fp, so every pragma is dropped and each function keeps its
// original arithmetic expression; `float` is f32.  main is added so the file
// links and every function is exercised (upstream is -fsyntax-only).
fn f1(a0: f32, b: f32, c: f32) -> f32 {
    var a: f32 = a0;
    a = b + c;
    return a * b + c;
}

fn f2(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp reassociate(on)
    return (a + b) + c;
}

fn f3(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp reassociate(off)
    return (a - b) - c;
}

fn f4(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp eval_method(double)
    // #pragma clang fp reassociate(on)
    return (a * c) - (b * c);
}

fn f4_reciprocal(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp eval_method(double)
    // #pragma clang fp reciprocal(on)
    return (a * c) / (b * c);
}

fn f4_reciprocal_reassociate(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp eval_method(double)
    // #pragma clang fp reciprocal(on) reassociate(on)
    return (a * c) / (b * c);
}

fn f2_reciprocal(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp reciprocal(on)
    return (a + b) / c;
}

fn f3_reciprocal(a: f32, b: f32, c: f32) -> f32 {
    // #pragma clang fp reciprocal(off)
    return (a - b) / c;
}

fn main() -> i32 {
    var a: f32 = 1.0;
    var b: f32 = 2.0;
    var c: f32 = 4.0;
    var sum: f32 = f1(a, b, c) + f2(a, b, c) + f3(a, b, c) + f4(a, b, c)
        + f4_reciprocal(a, b, c) + f4_reciprocal_reassociate(a, b, c)
        + f2_reciprocal(a, b, c) + f3_reciprocal(a, b, c);
    if (sum == 0.0) { return 1; }
    return 0;
}
