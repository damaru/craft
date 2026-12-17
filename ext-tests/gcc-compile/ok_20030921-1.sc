// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030921-1.c
// tags: portable c89
// c-note: the forward declaration of f is dropped and its
// c-note: definition reordered before g (SafeC has no forward
// c-note: fn declarations); static inline on f is dropped.
fn f() -> void {
}
fn g(x: () -> void) -> void {
    x();
}
fn h() -> void {
    g(f);
}
fn main() -> i32 {
    h();
    return 0;
}
