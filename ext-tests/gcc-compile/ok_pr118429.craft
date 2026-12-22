// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr118429.c
// tags: portable c89
// c-note: Unnamed prototypes h/i become named extern "C" declarations.
extern "C" {
    fn h(a0: c_long, a1: c_long, a2: c_long, a3: c_long, a4: c_long, a5: c_long, a6: c_long, a7: c_long, a8: c_long, a9: c_long) -> void;
    fn i(a0: c_long, a1: c_long, a2: c_long, a3: c_long, a4: c_long, a5: c_long, a6: c_long, a7: c_long, a8: c_long, a9: c_long) -> c_long;
}
fn f(a0: c_long, a1: c_long, a2: c_long, a3: c_long, a4: c_long, a5: c_long, a6: c_long, a7: c_long, a8: c_long, a9: c_long) -> void {
    i(a0, a1, a2, a3, a4, a5, a6, a7, a8, a9);
    h(a0, (1 as c_long), (1 as c_long), (1 as c_long), (1 as c_long), (1 as c_long), (1 as c_long), (1 as c_long), (0 as c_long), (0 as c_long));
}
