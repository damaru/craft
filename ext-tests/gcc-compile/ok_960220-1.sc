// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960220-1.c
// tags: portable c89
// c-note: the uninitialised b is zero here.
fn f() -> void {
    var a: c_ulonglong = 0;
    var b: c_ulonglong = 0;
    while (b > a) {
    }
}
