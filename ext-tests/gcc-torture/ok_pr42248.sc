// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42248.c
// tags: portable c99 needs-libc gcc-ext
// c-note: _Complex double becomes a struct pair Cx_d (re, im) with
// c-note: componentwise equality; (_Complex double)1 becomes
// c-note: { re: 1.0, im: 0.0 }. p->a store is in unsafe through a
// c-note: var local copy of the pointer parameter (E003).
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct Cx_d {
    re: f64,
    im: f64
}
struct Scf10 {
    a: Cx_d,
    b: Cx_d
}
var g1s: Scf10 = Scf10 { a: Cx_d { re: 0.0, im: 0.0 }, b: Cx_d { re: 0.0, im: 0.0 } };
fn check(x: Scf10, y: Cx_d) -> void {
    if (x.a.re != y.re || x.a.im != y.im) {
        abort();
    }
}
fn init(p: ptr Scf10, y: Cx_d) -> void {
    var pp: ptr Scf10 = p;
    unsafe {
        (*pp).a = y;
    }
}
fn main() -> i32 {
    var one: Cx_d = Cx_d { re: 1.0, im: 0.0 };
    var gp: ptr Scf10 = null;
    var gv: Scf10 = Scf10 { a: Cx_d { re: 0.0, im: 0.0 }, b: Cx_d { re: 0.0, im: 0.0 } };
    unsafe {
        gp = (&g1s) as ptr Scf10;
        init(gp, one);
        gv = g1s;
    }
    check(gv, one);
    return 0;
}
