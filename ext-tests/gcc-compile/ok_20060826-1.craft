// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060826-1.c
// tags: portable c99 gcc-ext
// c-note: _Complex double is represented as a struct pair
// c-note: (re, im); only passing and returning values is used.
struct cplx_d {
    re: f64,
    im: f64
}
type S = cplx_d;
extern "C" {
    fn bar() -> S;
    fn quux(a: S, b: S) -> void;
}
fn foo() -> void {
    quux(bar(), bar());
}
