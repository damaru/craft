// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921004-1.c
// tags: portable c89
// c-note: unspecified parameters become none; the uninitialized
// c-note: pointers are null-initialized and both dereferences are
// c-note: inside unsafe.
fn f() -> c_longlong {
    var g: ptr c_longlong = null;
    var s: ptr c_longlong = null;
    unsafe {
        return *g + *s;
    }
}
