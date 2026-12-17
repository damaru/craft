// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/complex-1-lib.c
// tags: portable c99 needs-libc gcc-ext
// c-note: harness helper library translated standalone (no main). _Complex
// c-note: has no SafeC spelling, so each complex type becomes a struct pair
// c-note: (re, im) and long double maps to f64. ~z (conjugate) becomes
// c-note: (re, -im); __real__/__imag__ become the re/im fields. The extern
// c-note: inside_main becomes a zero-initialised var global read inside
// c-note: unsafe, and ABORT_INSIDE_MAIN aborts when it is nonzero.
struct CxF { re: f32, im: f32 }
struct CxD { re: f64, im: f64 }
struct CxL { re: f64, im: f64 }
var inside_main: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn abort_inside_main() -> void {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
}
fn conjf(z: CxF) -> CxF {
    abort_inside_main();
    return CxF { re: z.re, im: 0.0 as f32 - z.im };
}
fn conj(z: CxD) -> CxD {
    abort_inside_main();
    return CxD { re: z.re, im: 0.0 - z.im };
}
fn conjl(z: CxL) -> CxL {
    abort_inside_main();
    return CxL { re: z.re, im: 0.0 - z.im };
}
fn crealf(z: CxF) -> f32 {
    abort_inside_main();
    return z.re;
}
fn creal(z: CxD) -> f64 {
    abort_inside_main();
    return z.re;
}
fn creall(z: CxL) -> f64 {
    abort_inside_main();
    return z.re;
}
fn cimagf(z: CxF) -> f32 {
    abort_inside_main();
    return z.im;
}
fn cimag(z: CxD) -> f64 {
    abort_inside_main();
    return z.im;
}
fn cimagl(z: CxL) -> f64 {
    abort_inside_main();
    return z.im;
}
