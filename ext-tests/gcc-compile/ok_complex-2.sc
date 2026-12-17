// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/complex-2.c
// tags: portable c99 gcc-ext
// c-note: _Complex float becomes the cx_float struct pair (re/im);
// c-note: __imag__ x becomes x.im. The bodiless f prototype becomes
// c-note: an extern "C" declaration. The void * global a is a var
// c-note: global written inside unsafe (a scalar const null pointer
// c-note: would be E601).
struct cx_float {
    re: f32,
    im: f32
}
var a: ptr void = null;
extern "C" {
    fn f() -> cx_float;
}
fn g() -> cx_float {
    var x: cx_float = f();
    x.im = 1.0;
    if (x.im != 1.0) {
        unsafe {
            a = (&x) as ptr void;
        }
    }
    return x;
}
