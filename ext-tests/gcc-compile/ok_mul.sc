// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/mul.c
// tags: portable c89
// c-note: the p[0] store is inside unsafe.
fn mulqi(p: ptr c_char, a: c_char, b: c_char) -> void {
    unsafe {
        p[0 as usize] = a / b;
    }
}
