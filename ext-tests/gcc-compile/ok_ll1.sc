// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ll1.c
// tags: portable c89
// c-note: both operands of the shift are c_longlong because SafeC requires
// c-note: the shift count to match the left operand type (E300).
fn foo(a: c_longlong) -> c_longlong {
    return a + ((10230101 as c_longlong) << (32 as c_longlong)) + 7561;
}
