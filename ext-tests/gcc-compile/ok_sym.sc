// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sym.c
// tags: portable c89
// c-note: (int)&foo is spelled by taking the address first,
// c-note: then casting ptr void -> c_ulong -> i32 inside unsafe.
// c-note: K&R empty parameter list normalized.
fn foo() -> i32 {
    unsafe {
        return (((&foo) as ptr void) as c_ulong) as i32;
    }
}
