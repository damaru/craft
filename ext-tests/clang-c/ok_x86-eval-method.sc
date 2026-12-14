// source: refs/rust/src/llvm-project/clang/test/Sema/x86-eval-method.c
// tags: sema x86
// review: ok
// c-note: upstream is -emit-llvm -verify in two configurations
// (-ffp-eval-method=source with SSE off expects the warning "setting
// the floating point evaluation method to `source` on a target
// without SSE is not supported" on add1 and add2; with SSE on it
// expects no diagnostics). SafeC has no fp-eval-method pragma or
// target-feature flags, so the #pragma clang fp eval_method(source)
// in add2 is dropped and the expected-warning expectations are
// dropped with them (an ok_ file must check clean). add1/add2 keep
// their C float(float,float,float) shape as f32 in SafeC. main is
// added for run mode (the C test has none) and checks both return
// 0.0 for zero inputs.
fn add1(a: f32, b: f32, c: f32) -> f32 { return a + b + c; }
fn add2(a: f32, b: f32, c: f32) -> f32 { return a + b + c; }
fn main() -> i32 {
    if (add1(0.0, 0.0, 0.0) != 0.0) { return 1; }
    if (add2(0.0, 0.0, 0.0) != 0.0) { return 1; }
    return 0;
}
