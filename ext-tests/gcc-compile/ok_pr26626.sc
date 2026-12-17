// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr26626.c
// tags: portable c89
// c-note: (U *)&rv is formed inside unsafe from the var global rv;
// c-note: rv0->d is spelled (*rv0).d inside unsafe.
union U {
    d: i32
}
var rv: i32 = 0;
fn breakme() -> void {
    var rv0: ptr U = null;
    var pretmp: ptr U = null;
    unsafe {
        pretmp = (&rv) as ptr U;
    }
    rv0 = pretmp;
    unsafe {
        (*rv0).d = 42;
    }
}
