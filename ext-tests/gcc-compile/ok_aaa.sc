// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/aaa.c
// tags: portable c89
// c-note: K&R definition normalized to typed i32 parameters/return;
// c-note: a and b are var parameters because the swap assigns them.
fn foo(var a: i32, var b: i32) -> i32 {
    var t: i32 = 0;
    while (b < 0) {
        t = a;
        a = b;
        b = t;
    }
    return a + b;
}
