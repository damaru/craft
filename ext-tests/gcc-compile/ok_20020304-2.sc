// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020304-2.c
// tags: portable c89
// c-note: volatile on a is dropped. The global pointer a is
// c-note: dereferenced inside unsafe; the bool result is cast to
// c-note: c_uchar and returned.
var a: ptr c_ulonglong = null;
fn foo() -> c_uchar {
    var bval: bool = false;
    unsafe {
        bval = (*a) != (0 as c_ulonglong);
    }
    return bval as i32 as c_uchar;
}
