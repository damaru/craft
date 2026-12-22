// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/900407-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. K&R definition normalised to
// c-note: typed parameters (a/b are implicit i32). 0xffff0000 is
// c-note: spelled as the i32 value -65536 (0 - 65536), because the
// c-note: literal itself is rejected (E313); the addition then wraps
// c-note: as in C. Stores through p are inside unsafe. Falling off
// c-note: the end becomes return 0.
fn foo(a: i32, b: i32, p: ptr i32) -> i32 {
    var c: i32 = 0;
    var big: i32 = 0 - 65536;
    unsafe {
        p[1] = a + 4096;
    }
    c = b + big;
    if ((b + big) == 0) {
        c += 1;
    }
    unsafe {
        p[2] = c;
    }
    return 0;
}
