// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG16.c
// tags: portable c89
// c-note: K&R definition normalised (int* parameter is a var
// c-note: parameter because the body steps it); *a++ is sequenced
// c-note: (read, then step) inside unsafe. 0x80000000 is built as
// c-note: (0-2147483647)-1 (E313). The implicit-int function falls
// c-note: off the end; a return 0 is added.
fn setgetlen(var a: ptr i32) -> i32 {
    var mask: i32 = (0 - 2147483647) - 1;
    var cont: bool = true;
    while (cont) {
        var v: i32 = 0;
        unsafe {
            v = *a;
            a = a + 1;
        }
        cont = ((v & mask) != 0);
    }
    return 0;
}
