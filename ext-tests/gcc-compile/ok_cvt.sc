// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/cvt.c
// tags: portable c89
// c-note: K&R definition normalised (unsigned char * -> ptr
// c-note: c_uchar). The *p dereference is inside unsafe; the local a is
// c-note: unused, as in C. The dg line is dropped.
fn foo(p: ptr c_uchar) -> i32 {
    var a: c_uchar = 0;
    var v: c_uchar = 0;
    unsafe {
        v = *p;
    }
    if ((v as i32) > 0) {
        return 1;
    }
    return 0;
}
