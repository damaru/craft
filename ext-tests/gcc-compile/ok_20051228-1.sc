// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20051228-1.c
// tags: portable c89
// c-note: the negative shift count is UB in C (the source comment
// c-note: notes the compiler must not ICE on it); it is kept as
// c-note: written for this compile-only test.
extern "C" {
    fn bar() -> void;
}
fn foo(x: c_long) -> void {
    if (((x >> -2) & 1) != 0) {
        bar();
    }
}
