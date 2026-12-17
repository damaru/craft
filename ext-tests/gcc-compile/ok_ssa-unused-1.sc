// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ssa-unused-1.c
// tags: portable c89
// c-note: dg lines dropped. void f() is a no-parameter void fn
// c-note: here; (void)&unused becomes the address assignment.
fn f() -> void {
    var unused: i32 = 3;
    var addr: ptr i32 = (&unused) as ptr i32;
}