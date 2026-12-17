// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020530-1.c
// tags: portable c89
// c-note: the ternaries are sequenced as if/else returns.
extern "C" {
    fn foo1() -> c_uchar;
    fn foo2() -> c_ushort;
}
fn bar1() -> i32 {
    var q: c_uchar = foo1();
    if (q < (128 as c_uchar)) {
        return 64;
    }
    return 0;
}
fn bar2() -> i32 {
    var h: c_ushort = foo2();
    var lim: c_ushort = 32768;
    if (h < lim) {
        return 64;
    }
    return 0;
}
