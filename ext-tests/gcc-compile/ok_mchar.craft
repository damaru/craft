// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mchar.c
// tags: portable c89
// c-note: dereferences are inside unsafe; the (char) x test is
// c-note: spelled as a c_char comparison.
fn foo(a: ptr c_char, b: ptr c_char) -> i32 {
    var x: i32 = 0;
    unsafe {
        *a = *b;
        x = *b as i32;
    }
    if ((x as c_char) != (0 as c_char)) {
        return 1;
    } else {
        return 0;
    }
}
