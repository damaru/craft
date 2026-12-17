// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070531-1.c
// tags: portable c99
// c-note: deref writes, the pointer ordering a < b and the ternary are
// c-note: inside unsafe; the ternary is sequenced as if/else.
fn f(a: ptr i32, b: ptr i32) -> ptr i32 {
    var c: ptr i32 = null;
    unsafe {
        *a = 1;
        *b = 2;
        if (a < b) {
            c = a;
        } else {
            c = b;
        }
    }
    if (c != null) {
        return c;
    } else {
        return a;
    }
}
