// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/acc.c
// tags: portable c89
// c-note: K&R definition normalized; the (short) cast becomes a
// c-note: c_short value (unused, as in C).
fn foo(a: i32) -> i32 {
    var b: i32 = a + 1;
    var c: c_short = a as c_short;
    if (b != 0) {
        return b;
    }
    return 1;
}
