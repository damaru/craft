// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000314-2.c
// tags: portable c89 needs-libc
// c-note: __SIZE_TYPE__ becomes usize; the discarded malloc result is
// c-note: kept in a local.
extern "C" {
    fn malloc(n: usize) -> ptr void;
}
fn toto() -> void {
    var p: ptr void = malloc(100);
}
