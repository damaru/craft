// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xor.c
// tags: portable c89
// c-note: K&R parameters normalized to typed i32 fn parameters
// c-note: (implicit int); parameter b is unused, as in C.
fn foo(a: i32, b: i32) -> i32 {
    return ~(a ^ ~123);
}
