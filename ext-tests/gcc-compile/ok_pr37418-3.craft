// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37418-3.c
// tags: portable c89 gcc-ext
// c-note: the const attributes on f and on the parameter
// c-note: type are dropped; p=f takes the address of f as
// c-note: ptr ft inside unsafe. p is a var parameter because
// c-note: the body assigns it.
type ft = (i32) -> void;
extern "C" {
    fn f(x: i32) -> void;
}
fn f2(var p: ptr ft) -> void {
    unsafe { p = (&f) as ptr ft; }
}
