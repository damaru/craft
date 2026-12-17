// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xzz.c
// tags: portable c89
// c-note: K&R parameters normalized to typed i32 fn parameters.
// c-note: The (char) cast value is promoted to i32 explicitly
// c-note: because the shift amount must match the left operand type.
fn foo(a: i32, b: i32) -> i32 {
    return a >> ((b as c_char) as i32);
}
