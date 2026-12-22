// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr35468.c
// tags: portable c89
// c-note: writing through (char *)"c" is concretised to a mutable local
// c-note: c_char array holding 'c' and the terminator; the pointer write
// c-note: is inside unsafe.
fn foo() -> void {
    var arr: [2]c_char = ['c' as c_char, 0];
    unsafe {
        var p: ptr c_char = (&arr[0]) as ptr c_char;
        *p = 'x' as c_char;
    }
}
