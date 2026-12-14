// source: refs/rust/src/llvm-project/clang/test/Sema/complex-inc-dec.c
// tags: sema c99
// review: ok
// c-note: upstream expects ++/-- on _Complex float/double/long double to
// warn as C2y extension (12 warnings). SafeC has no complex types, so each
// is modelled as [2]f64 (real, imag) per ok_complex-promotion.sc; ++/-- on a
// complex in C increments only the real part, so each becomes re += 1 /
// re -= 1 keeping the C sequence (pre ++cf, --cf, post cf++, cf--). Variables
// zero-initialised (C uninitialised cf/cd/cld; zero is deliberate, TRANSLATION
// "int x; -> var x = 0"). `test` reserved n-a (func kept). main added (C has
// none) and asserts net real part returns to 0 after +1-1+1-1 pairs.
fn func() -> i32 {
    var cf: [2]f64 = [0.0, 0.0];
    var cd: [2]f64 = [0.0, 0.0];
    var cld: [2]f64 = [0.0, 0.0];
    cf[0] += 1.0;
    cd[0] += 1.0;
    cld[0] += 1.0;
    cf[0] -= 1.0;
    cd[0] -= 1.0;
    cld[0] -= 1.0;
    cf[0] += 1.0;
    cd[0] += 1.0;
    cld[0] += 1.0;
    cf[0] -= 1.0;
    cd[0] -= 1.0;
    cld[0] -= 1.0;
    if (cf[0] != 0.0) { return 1; }
    if (cd[0] != 0.0) { return 1; }
    if (cld[0] != 0.0) { return 1; }
    return 0;
}

fn main() -> i32 {
    return func();
}
