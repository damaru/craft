// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/test-flow.c
// tags: portable c89
// c-note: K&R definition normalized (implicit int parameters and
// c-note: return); b is a var parameter because the body assigns it.
fn foo(a: i32, var b: i32, c: i32, d: i32) -> i32 {
    if (a < 0) {
        b = c;
    } else {
        b = d;
    }
    return b + 75;
}
