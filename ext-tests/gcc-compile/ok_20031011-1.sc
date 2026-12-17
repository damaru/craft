// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031011-1.c
// tags: portable c89 gcc-ext
// c-note: the anonymous struct becomes the named struct A_s; the
// c-note: GNU nested function y is lifted to a top-level
// c-note: y_lifted taking a ptr to the captured a (SafeC has no
// c-note: nested functions); b is a var global assigned in unsafe.
struct A_s {
    a: i32,
    f: i32
}
var b: ptr A_s = null;
fn y_lifted(ap: ptr A_s) -> void {
    unsafe {
        (*ap).a = 0;
    }
}
fn x(var a: A_s) -> void {
    unsafe {
        b = (&a) as ptr A_s;
    }
    y_lifted((&a) as ptr A_s);
}
