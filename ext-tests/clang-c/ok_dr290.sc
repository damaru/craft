// source: refs/rust/src/llvm-project/clang/test/C/drs/dr290.c
// tags: dr
// review: ok
// c-note: upstream is -ast-dump FileCheck-only: with
// #pragma clang fp eval_method(double), in
// (float)(123.0F * 2.0F) == (float)246.0F the multiply is promoted
// to double (FPEvalMethod=1 on the inner cast) and then cast back
// to float for the comparison, so the static_assert holds. SafeC
// has no fp-eval-method pragma or _Static_assert, so the promoted
// computation is written explicitly: f32 123.0 * 2.0 cast to f64
// (the double eval), cast back to f32, compared equal to f32 246.0.
// main added for run mode (C has only the static_assert).
fn dr290() -> i32 {
    var bad: i32 = 0;
    var f: f32 = 123.0;
    var prod_d: f64 = (f * 2.0) as f64;
    var back: f32 = prod_d as f32;
    var want: f32 = 246.0;
    if (back != want) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr290() != 0) { bad += 1; }
    return bad;
}
