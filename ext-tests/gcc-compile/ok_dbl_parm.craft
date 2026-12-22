// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dbl_parm.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters (double ->
// c-note: f64, int -> i32). The dg line is dropped.
fn foo(a: f64, b: i32, c: f64) -> f64 {
    if (b != 0) {
        return a + c;
    } else {
        return a - c;
    }
}
