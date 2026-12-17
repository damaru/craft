// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr100106.c
// tags: portable c99 gcc-ext
// c-note: float _Complex becomes the struct pair complex_f (re,
// c-note: im); the {1.0f} union initialiser sets b to 1 + 0i. The
// c-note: union tag a becomes a_u. The g prototype becomes an
// c-note: extern "C" declaration.
struct complex_f {
    re: f32,
    im: f32
}
union a_u {
    b: complex_f,
    c: c_longlong
}
extern "C" {
    fn g(v: a_u) -> void;
}
fn e() -> void {
    var f: a_u = a_u { b: complex_f { re: 1.0, im: 0.0 } };
    g(f);
}
