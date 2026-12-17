// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr36125.c
// tags: portable c89
// c-note: long double maps to f64 (no wider float type); &x is taken as
// c-note: ptr f64.
extern "C" {
    fn bar(p: ptr f64) -> void;
}
fn foo(x: f64) -> i32 {
    bar((&x) as ptr f64);
    return 0;
}
