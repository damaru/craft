// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/tmp.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int parameters and
// c-note: return); the boolean result becomes 1/0.
fn foo(a: i32, b: i32) -> i32 {
    if ((a - b) == 0) {
        return 1;
    } else {
        return 0;
    }
}
