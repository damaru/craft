// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bge.c
// tags: portable c89
// c-note: K&R definition normalised; the implicit-int return type
// c-note: converts the double result a to i32 on the second path.
fn foo(a: f64) -> i32 {
    if (a >= 0.0) {
        return 1;
    }
    return a as i32;
}
