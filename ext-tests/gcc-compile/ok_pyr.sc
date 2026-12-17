// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pyr.c
// tags: portable c89
// c-note: implicit int return type; the fall-off end returns 0.
fn foo(a: ptr c_char) -> i32 {
    var b: c_char = 0;
    var c: i32 = 0;
    unsafe {
        b = *a;
    }
    c = b as i32;
    if (c < 0) {
        return 1;
    }
    unsafe {
        a[1 as usize] = b;
    }
    return 0;
}
