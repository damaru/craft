// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-8.c
// tags: portable c89 gcc-ext
// c-note: K&R definition normalised. The local named x is renamed xv
// c-note: (it shadows the function name). Pointer-to-int conversion is
// c-note: inside unsafe. Implicit-int return normalised to void.
fn x(p: ptr i32) -> void {
    var xv: i32 = 0;
    unsafe {
        xv = p as i32;
    }
}
