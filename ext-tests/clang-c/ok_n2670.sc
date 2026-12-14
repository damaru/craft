// source: refs/rust/src/llvm-project/clang/test/C/C23/n2670.c
// tags: conformance c23
// review: ok
// c-note: upstream is _Static_assert-only (-verify, expected-no-diagnostics)
// for N2670 zeros compare equal: -1*0.0 == 0.0 and !(-1*0.0 < 0.0) as
// constant expressions. SafeC has no _Static_assert, so both become runtime
// f64 checks in main (added; the C test has none): `-1 *` is spelled via a
// typed i32 -1 cast to f64 in a helper (mixed int/float arithmetic is E300
// and literal casts are E314), giving the signed -0.0 product, and
// `!(x < 0.0)` becomes the plain `x < 0.0` check (a -0.0 is neither < 0.0
// nor != 0.0, which is exactly the C23 rule being asserted).
fn neg_one_f64() -> f64 {
    var n: i32 = 0 - 1;
    var d: f64 = n as f64;
    return d;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var z: f64 = 0.0;
    var prod: f64 = neg_one_f64() * z;
    if (prod != 0.0) { bad += 1; }
    if (prod < 0.0) { bad += 1; }
    return bad;
}
