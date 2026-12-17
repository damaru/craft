// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr57331.c
// tags: portable c89 gcc-ext
// c-note: __INTPTR_TYPE__ is spelled isize. The integer-to-
// c-note: pointer casts and the pointer-to-integer cast are
// c-note: inside unsafe.
fn foo(x: i32) -> i32 {
    var p: ptr void = null;
    if (x != 0) {
        unsafe {
            p = (1 as isize) as ptr void;
        }
    }
    var b: isize = 0;
    unsafe {
        b = p as isize;
    }
    if (b != 0) {
        return 0;
    }
    return 1;
}
