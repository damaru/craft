// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG4.c
// tags: portable c89
// c-note: the uninitialised char local is zero-initialised and
// c-note: widened to i32 for the xor/compare, as in C. The boolean
// c-note: result is returned as 1/0.
fn foo() -> i32 {
    var c: c_char = 0;
    var ci: i32 = c as i32;
    if ((ci ^ 30) > (ci ^ 40)) {
        return 1;
    }
    return 0;
}
