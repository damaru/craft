// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38969.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __complex__ float becomes a struct pair (re, im);
// c-note: __real__/__imag__ assignments become field stores and the
// c-note: complex equality test becomes a componentwise test.
// c-note: __attribute__((noinline)) is dropped.
extern "C" {
    fn abort() -> void;
}
struct Cx_f {
    re: f32,
    im: f32
}
fn foo(x: Cx_f) -> Cx_f {
    return x;
}
fn bar(x: Cx_f) -> Cx_f {
    return foo(x);
}
fn main() -> i32 {
    var a: Cx_f = Cx_f { re: 0.0, im: 0.0 };
    a.re = 9.0;
    a.im = 42.0;
    var b: Cx_f = bar(a);
    if (a.re != b.re || a.im != b.im) {
        abort();
    }
    return 0;
}
