// source: refs/rust/src/llvm-project/clang/test/Sema/x86_64-linux-android.c
// tags: sema target
// review: fixed read of the `var` f64 global wrapped in a statement-form `unsafe` block (ISS-173/E401; const f64 is E603/ISS-184)
// c-note: expected-no-diagnostics upstream (sizeof/alignof array-length
// probes and a PCH ast-print check): on x86_64-linux-android long double
// is 16 bytes with 16-byte alignment, checked with
// `extern int a[sizeof(long double)==16 ? 1 : -1]`, and foo is the
// decimal literal 1.0E4000L. SafeC gaps (named per instructions):
// sizeof(T) fails build with E600-slice: cannot lower (verified:
// the sibling ok_i386-linux-android.sc using sizeof(f64) passes check
// but fails safec build), there is no long double/__float128 type
// (`f128` is E200 unresolved), and a 1.0e4000 literal lowers to
// INFINITY which the C emitter leaves undeclared (gcc error, verified
// with a probe). Restructure: the two array-length probes are dropped
// and recorded here (upstream's point was their compile-time validity,
// not a runtime value), long double folds to f64 -- the widest SafeC
// float, as in sibling ok_i386-linux-android.sc -- and the literal
// becomes the finite 1.0e308, asserted nonzero and > 1.0e307. The
// global stays `var` because `const X: f64` is E603 (a float in
// compile-time code, ISS-184), so the read is a statement-form unsafe
// block. main is added for run mode; the C test has none.
var foo: f64 = 1.0e308;
fn main() -> i32 {
    var bad: i32 = 0;
    var v: f64 = 0.0;
    unsafe { v = foo; }
    if (v == 0.0) { bad += 1; }
    if (v < 1.0e307) { bad += 1; }
    return bad;
}
