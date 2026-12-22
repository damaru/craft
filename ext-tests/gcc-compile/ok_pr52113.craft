// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr52113.c
// tags: portable c89
// c-note: the C promotion of v2 * 1000L is spelled in c_ulong; the
// c-note: var globals are read and written inside unsafe.
var v1: c_ulong = 0;
var v2: c_uchar = 0;
fn foo() -> void {
    unsafe {
        if (v1 > ((v2 as c_ulong) * (1000 as c_ulong))) {
            v1 = 0 as c_ulong;
        }
    }
}
