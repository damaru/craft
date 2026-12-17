// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/comb.c
// tags: portable c89
// c-note: K&R definition normalised; implicit-int parameters and
// c-note: return become i32. The dg line is dropped.
fn foo(a: i32, b: i32) -> i32 {
    var c: i32 = a & b;
    if (((a & b)) == 0) {
        return 0;
    }
    return c;
}
