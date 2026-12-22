// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/andsparc.c
// tags: portable c89
// c-note: the r[0] reads are sequenced through temps inside unsafe.
fn foo(p: ptr i32) -> i32 {
    var a: i32 = 123456;
    var b: i32 = 0;
    unsafe {
        a += p[0];
        b = p[0];
    }
    if (a == 0) {
        return b;
    }
    return 1;
}
