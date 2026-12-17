// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/940611-1.c
// tags: portable c89
// c-note: both do-while(0) bodies are the empty/labelled statement and
// c-note: run once, so they unwrap to the label; the second do-while
// c-note: is unreachable after goto L and is dropped. The goto stays
// c-note: inside unsafe.
fn f() -> void {
    unsafe {
        L: ;
        goto L;
    }
}
