// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/compound-literal-3.c
// tags: portable c99 gcc-ext
// c-note: _Complex float becomes the cx_float struct pair; x + 1 adds
// c-note: 1.0 to the real part. &(_Complex float){x+1} becomes the
// c-note: address of a named local temporary. The bodiless f
// c-note: prototype becomes an extern "C" declaration.
struct cx_float {
    re: f32,
    im: f32
}
extern "C" {
    fn f(p: ptr cx_float) -> i32;
}
fn g(x: cx_float) -> i32 {
    var tmp: cx_float = cx_float { re: x.re + 1.0, im: x.im };
    return f((&tmp) as ptr cx_float) + f((&x) as ptr cx_float);
}
