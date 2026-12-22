// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47150.c
// tags: portable c99 gcc-ext
// c-note: float _Complex is represented as a struct pair (re, im);
// c-note: complex addition, division by a real and multiplication by
// c-note: a real are expanded componentwise.
// c-note: foo is an extern "C" declaration returning the pair type.
struct CF {
    re: f32,
    im: f32
}
extern "C" {
    fn foo(a: f32, b: f32) -> CF;
}
fn bar() -> void {
    var w: f32 = 2.0;
    var a1: CF = foo(0.0, w);
    var a2: CF = foo(1.0, w);
    var dre: f32 = a2.re / w;
    var dim: f32 = a2.im / w;
    var b: CF = CF { re: (0.5 as f32) * (a1.re + dre), im: (0.5 as f32) * (a1.im + dim) };
}
