// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/w.c
// tags: portable c89
fn foo(a: c_ushort, b: c_ushort) -> i32 {
    return (a as i32) + (b as i32);
}
