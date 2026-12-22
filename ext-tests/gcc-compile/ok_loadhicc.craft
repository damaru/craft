// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/loadhicc.c
// tags: portable c89
// c-note: xtype is i32; p is a var parameter because p[1] is written through
// c-note: it. The (unsigned) p[1] > 0 test is spelled as a c_uint compare.
fn foo(var p: ptr i32, pc: ptr c_char) -> i32 {
    var a: i32 = 0;
    var b: c_uint = 0;
    unsafe {
        a = *p;
        p[1] = a;
        if ((p[1] as c_uint) > 0) {
            return 1;
        }
    }
    return a;
}
