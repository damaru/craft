// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xfoo.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int parameter and
// c-note: return); the boolean result becomes 1/0.
fn foo(a: i32) -> i32 {
    if ((a & (~0xfff)) == 0) {
        return 1;
    } else {
        return 0;
    }
}
