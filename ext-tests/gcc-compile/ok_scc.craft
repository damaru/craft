// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/scc.c
// tags: portable c89
// c-note: the forward goto to the return-1 tail is flattened to a
// c-note: structured if; implicit int parameters.
fn foo(a: i32, b: i32) -> i32 {
    if (a < 0) {
        return 1;
    }
    if (a == 0) {
        return 2;
    }
    return 3;
}
