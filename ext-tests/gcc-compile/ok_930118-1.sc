// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930118-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU __label__ declaration and its (unused) label are
// c-note: dropped, leaving the plain call to p. p is given an
// c-note: extern C declaration; f (implicit int) adds return 0.
extern "C" {
    fn p() -> i32;
}
fn f() -> i32 {
    p();
    return 0;
}
