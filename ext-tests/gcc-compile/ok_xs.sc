// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xs.c
// tags: portable c89
// c-note: K&R parameters normalized to typed i32 fn parameters and
// c-note: declared var because the loop headers assign to them
// c-note: directly (no shadowing loop variable).
fn foo(var a: i32, var b: i32) -> i32 {
    for (b = 0; b < 10; b += 1) { }
    for (a = 0; a < 10; a += 1) { }
    a = b << 1;
    return a;
}
