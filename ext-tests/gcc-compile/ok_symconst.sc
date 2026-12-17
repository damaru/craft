// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/symconst.c
// tags: portable c89
// c-note: (int)foo casts the function value itself; spelled via
// c-note: its address first: ptr void -> c_ulong -> i32 inside
// c-note: unsafe. K&R empty parameter list normalized.
fn foo() -> i32 {
    unsafe {
        return (((&foo) as ptr void) as c_ulong) as i32;
    }
}
