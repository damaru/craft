// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070614-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Complex has no SafeC type, so it is represented as a struct
// c-note: pair (re, im) of f32; complex equality becomes componentwise
// c-note: comparison; 1.0iF * i becomes Cplx { re: 0.0, im: i }; the
// c-note: pure attribute on bar is dropped; reads of the global v are
// c-note: inside unsafe.
struct Cplx {
    re: f32,
    im: f32,
}
var v: Cplx = Cplx { re: 3.0, im: 1.0 };
extern "C" {
    fn abort() -> void;
}
fn foo(z: Cplx, x: ptr i32) -> void {
    unsafe {
        if (z.re != v.re || z.im != v.im) {
            abort();
        }
    }
}
fn bar(z: Cplx) -> Cplx {
    unsafe {
        return v;
    }
}
fn baz() -> i32 {
    var a: i32 = 0;
    for (var i: i32 = 0; i < 6; i += 1) {
        foo(bar(Cplx { re: 0.0, im: i as f32 }), (&a) as ptr i32);
    }
    return 0;
}
fn main() -> i32 {
    baz();
    return 0;
}
