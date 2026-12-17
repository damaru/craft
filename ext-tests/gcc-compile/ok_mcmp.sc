// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mcmp.c
// tags: portable c89
// c-note: K&R definition normalised (the declaration order differs
// c-note: from the parameter list); x is a var parameter because
// c-note: the body increments it.
fn foo(ip: ptr i32, a: i32, var x: i32) -> i32 {
    if (a >= 1) {
        x += 1;
    }
    return x;
}
