// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/complex-1.c
// tags: portable c89 gcc-ext
// c-note: __complex__ int/float become struct pairs (re/im). Passing
// c-note: a complex value where int/float is expected takes the real
// c-note: part, so u/v receive x.re. The bodiless prototypes become
// c-note: extern "C" declarations.
struct cx_int {
    re: i32,
    im: i32
}
struct cx_float {
    re: f32,
    im: f32
}
extern "C" {
    fn u(a: i32, b: i32) -> void;
    fn v(a: f32, b: f32) -> void;
}
fn f(x: cx_int) -> void {
    u(0, x.re);
}
fn g(x: cx_float) -> void {
    v(0.0, x.re);
}
