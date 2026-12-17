// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37418-1.c
// tags: portable c89 gcc-ext
// c-note: the noreturn attributes on f and on the
// c-note: parameter type are dropped; p=f takes the address
// c-note: of f as ptr ft inside unsafe. p is a var parameter
// c-note: because the body assigns it.
type ft = (i32) -> void;
extern "C" {
    fn f(x: i32) -> void;
}
fn f2(var p: ptr ft) -> void {
    unsafe { p = (&f) as ptr ft; }
}
