// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070531-2.c
// tags: portable c89
// c-note: the int* 32767 cast, the pointer ordering and the stepping are
// c-note: inside unsafe as one while loop. The missing return is added
fn f() -> i32 {
    var a: ptr i32 = null;
    unsafe {
        a = null;
        while (a < ((32767 as usize) as ptr i32)) {
            a = a + 1;
        }
    }
    return 0;
}
