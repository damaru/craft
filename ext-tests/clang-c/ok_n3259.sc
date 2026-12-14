// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3259.c
// tags: conformance c2y
// review: ok
// c-note: upstream is FileCheck-only (+pre-c2y ++/-- on complex
// warnings): _Complex float f=__builtin_complex(1.0f,0.0f); f++; ++f;
// f--; --f; each inc/dec adds +/-1.0 to the real part only (imag stays).
// SafeC has no _Complex type or __builtin_complex, and `test` is a
// reserved name, so f becomes struct Cplx3259 {re:f32, im:f32} at
// (1.0, 0.0) and each ++/-- (pre/post identical here: no value used)
// becomes re += 1.0 / re -= 1.0 explicitly. The fn is renamed ctest
// (test reserved); main is added (C has none) and checks re returns to
// 1.0 and im stays 0.0 after the four ops.
struct Cplx3259 {
    re: f32,
    im: f32,
}

fn ctest(f: Cplx3259) -> Cplx3259 {
    var v: Cplx3259 = f;
    v.re += 1.0;
    v.re += 1.0;
    v.re -= 1.0;
    v.re -= 1.0;
    return v;
}

fn main() -> i32 {
    var f: Cplx3259 = Cplx3259 { re: 1.0, im: 0.0 };
    var r: Cplx3259 = ctest(f);
    if (r.re != 1.0) { return 1; }
    if (r.im != 0.0) { return 2; }
    return 0;
}
