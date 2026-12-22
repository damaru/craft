// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23435.c
// tags: portable c89
// c-note: *p = *a widens c_ulong to c_ulonglong with as inside unsafe.
fn foo(a: ptr c_ulong, p: ptr c_ulonglong) -> void {
    unsafe {
        *p = (*a) as c_ulonglong;
    }
}
