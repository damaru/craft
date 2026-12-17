// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr34966.c
// tags: portable c99 gcc-ext needs-libc needs-cpp
// c-note: the #if defined(__i386__) || defined(__x86_64__) branch is kept:
// c-note: the x87 asm moving __x into __result is the identity, so atan
// c-note: returns its argument (the #else spelling). sin/cos are not in
// c-note: c99.sc and are hand-declared.
extern "C" {
    fn sin(x: f64) -> f64;
    fn cos(x: f64) -> f64;
}
fn atan(x: f64) -> f64 {
    return x;
}
fn f(x: f64) -> f64 {
    var t: f64 = atan(x);
    return cos(t) + sin(t);
}
