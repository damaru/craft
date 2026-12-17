// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/test.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int parameter and
// c-note: return); the integer test value becomes a != 0 test.
fn foo(a: i32) -> i32 {
    if ((a & 38) != 0) {
        return 1;
    }
    return 0;
}
