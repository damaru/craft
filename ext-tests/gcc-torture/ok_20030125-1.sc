// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030125-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: weak attributes are dropped; #ifdef __OPTIMIZE__ is resolved as
// c-note: not defined (no builtin math constant folding in SafeC), leaving
// c-note: main returning 0. Implicit float/double conversions are explicit.
extern "C" {
    fn abort() diverges;
}
fn sin(a: f64) -> f64 {
    return a;
}
fn sinf(a: f32) -> f32 {
    abort();
}
fn floor(a: f64) -> f64 {
    abort();
}
fn floorf(a: f32) -> f32 {
    return a;
}
fn t(a: f32) -> f32 {
    return sin(a as f64) as f32;
}
fn q(a: f32) -> f32 {
    return floor(a as f64) as f32;
}
fn q1(a: f32) -> f64 {
    return floor(a as f64);
}
fn main() -> i32 {
    return 0;
}
