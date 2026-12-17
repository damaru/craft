// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921012-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU statement expression ({int x;0;}) is the constant
// c-note: 0 (x is unused), so the call is g(0). g is given an extern
// c-note: C declaration; f has implicit int return, spelled i32 with
// c-note: a fall-off return 0 added.
extern "C" {
    fn g(x: i32) -> i32;
}
fn f() -> i32 {
    g(0);
    return 0;
}
