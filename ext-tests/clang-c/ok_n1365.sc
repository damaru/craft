// source: refs/rust/src/llvm-project/clang/test/C/C11/n1365.c
// tags: conformance c11
// review: fixed the four empty if bodies now count failures and func returns the count, so main no longer returns 0 unconditionally
// c-note: upstream is FileCheck-only on the AST dump: four
// _Static_assert(123.0F * 2.0F == 246.0F) under #pragma fp eval_method
// (double / extended / source / cast-removal), checking the implicit cast
// shape per eval method. SafeC has no _Static_assert, no fp-eval pragma
// and no extended-precision evaluation, so each assert becomes the plain
// f32 runtime equality 123.0 * 2.0 == 246.0 computed in func (the double
// and extended widths collapse to f32; the cast-removal case is the same
// value). func keeps its name; main calling func is added (C has none).
fn func() -> i32 {
    var bad: i32 = 0;
    var a: f32 = 123.0;
    var b: f32 = a * 2.0;
    if (b != 246.0) { bad += 1; }
    var c: f32 = 123.0;
    var d: f32 = c * 2.0;
    if (d != 246.0) { bad += 1; }
    var e: f32 = 123.0;
    var g: f32 = e * 2.0;
    if (g != 246.0) { bad += 1; }
    var h: f32 = 123.0;
    var i: f32 = h * 2.0;
    if ((i as f64) != 246.0) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return func();
}
