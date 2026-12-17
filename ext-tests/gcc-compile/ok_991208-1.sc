// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/991208-1.c
// tags: portable c89
// c-note: fn and ptr are keywords in SafeC, so the function is
// c-note: renamed fn1 and the char* parameter is renamed p_in. The
// c-note: pointer subtraction and cast are inside unsafe.
fn fn1(p_in: ptr c_char) -> void {
    var p: ptr void = null;
    unsafe {
        p = (p_in - 12) as ptr void;
    }
}
