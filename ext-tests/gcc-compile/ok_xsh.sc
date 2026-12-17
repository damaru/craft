// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xsh.c
// tags: portable c89
// c-note: K&R parameters normalized to typed i32 fn parameters;
// c-note: parameter a is var because the body assigns to it.
fn foo(var a: i32, b: i32) -> i32 {
    a = b + b;
    if (a != 0) { return a; }
    return b;
}
