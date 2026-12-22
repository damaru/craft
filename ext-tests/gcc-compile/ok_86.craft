// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/86.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. K&R definitions are normalised
// c-note: to typed parameters; the pointer indexing is inside unsafe.
fn m32(a: ptr i32) -> void {
    unsafe {
        a[1] = a[0];
    }
}
fn m16(a: ptr c_short) -> void {
    unsafe {
        a[1] = a[0];
    }
}
fn m8(a: ptr c_char) -> void {
    unsafe {
        a[1] = a[0];
    }
}
