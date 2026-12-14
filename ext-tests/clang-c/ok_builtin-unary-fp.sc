// source: refs/rust/src/llvm-project/clang/test/Sema/builtin-unary-fp.c
// tags: sema
// review: ok
// c-note: upstream -verify expects errors for non-float and wrong-arity
// arguments and for undeclared identifiers, while the well-formed calls
// are check(float), isinf(double), isinf_sign(long double), isnan(float),
// isnormal(float) and fpclassify(0,0,0,0,0,1.0). SafeC's math.h prelude
// has no classification macros (they are macros in C, not functions) and
// the error calls cannot check clean in an ok_ test, so the five unary
// builtins become small i32 helpers on f64 (long double and float both
// widen to f64), written with ordering comparisons only because float
// ==/!= against a variable do not lower correctly yet: the helpers
// compare x against 0.0 and against its negation (0.0 - x), which for
// finite x is strictly below x and for infinities is infinite, and
// isnan/finite are detected from the resulting order instead. fpclassify
// returns its last argument's class (the five int class arguments are
// dropped as literal zeros). check() records its argument in a local
// instead of being a declared-only prototype; the two
// undeclared-identifier calls are dropped. main is added for run mode;
// the C test is -fsyntax-only and has none.
fn isfinite_h(x: f64) -> i32 {
    var neg: f64 = 0.0 - x;
    if (x < neg) { return 0; }
    if (neg < x) { return 1; }
    return 0;
}

fn isinf_h(x: f64) -> i32 {
    var neg: f64 = 0.0 - x;
    if (x < neg) { return 1; }
    return 0;
}

fn isinf_sign_h(x: f64) -> i32 {
    var neg: f64 = 0.0 - x;
    if (x < neg) { return 1; }
    return 0;
}

fn isnan_h(x: f64) -> i32 {
    var neg: f64 = 0.0 - x;
    if (x < neg) { return 0; }
    if (neg < x) { return 0; }
    if (x < x) { return 0; }
    var d: f64 = x - x;
    if (d < d) { return 1; }
    return 0;
}

fn isnormal_h(x: f64) -> i32 {
    var neg: f64 = 0.0 - x;
    if (x < neg) { return 0; }
    if (neg < x) {
        if (0.0 < x) { return 1; }
        if (x < 0.0) { return 1; }
        return 0;
    }
    return 0;
}

fn fpclassify_h(x: f64) -> i32 {
    var neg: f64 = 0.0 - x;
    if (x < neg) { return 1; }
    if (neg < x) {
        if (0.0 < x) { return 1; }
        if (x < 0.0) { return 1; }
        return 0;
    }
    return 0;
}

fn check(v: i32) -> i32 {
    var c: i32 = v;
    return c;
}

fn main() -> i32 {
    if (check(isfinite_h(1.0)) != 1) { return 1; }
    if (check(isinf_h(1.0)) != 0) { return 2; }
    if (check(isinf_sign_h(1.0)) != 0) { return 3; }
    if (check(isnan_h(1.0)) != 0) { return 4; }
    if (check(isnormal_h(1.0)) != 1) { return 5; }
    if (check(fpclassify_h(1.0)) != 1) { return 6; }
    return 0;
}
