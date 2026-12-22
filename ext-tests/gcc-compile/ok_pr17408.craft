// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr17408.c
// tags: portable c89 gcc-ext
// c-note: The duplicate extern int t / extern int t = 0 pair (dg
// c-note: -fpermissive) collapses to one defined var global; the
// c-note: implicitly declared h is declared extern "C" taking ptr i32.
// c-note: Borrowing/writing the global t is inside unsafe.
var t: i32 = 0;
extern "C" {
    fn h(p: ptr i32) -> i32;
}
fn f() -> void {
    unsafe {
        t = 0;
    }
}
fn g() -> void {
    unsafe {
        h((&t) as ptr i32);
    }
}
