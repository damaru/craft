// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37418-2.c
// tags: portable c89 gcc-ext
// c-note: volatile on the function type ft is dropped; the
// c-note: assignment takes the address of f as ptr ft inside
// c-note: unsafe. p is a var parameter because it is assigned.
type ft = (i32) -> void;
extern "C" {
    fn f(x: i32) -> void;
}
fn f2(var p: ptr ft) -> void {
    unsafe { p = (&f) as ptr ft; }
}
