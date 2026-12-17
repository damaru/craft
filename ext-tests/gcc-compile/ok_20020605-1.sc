// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020605-1.c
// tags: portable c89
// c-note: the uninitialised char *c is zero-initialised to null; the
// c-note: do{}while(1) is written as while(true).
fn f() -> void {
    var c: ptr c_char = null;
    while (true) {
        if (c != null) {
            break;
        }
    }
    if (c == null) {
        while (true) {
            f();
        }
    }
}
