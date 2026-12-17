// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr23233-1.c
// tags: portable c89 gcc-ext
// c-note: volatile on the pointee is dropped (no SafeC spelling).
// c-note: The null-pointer store *((volatile char *)0) = 0 is kept
// c-note: as a store through a null ptr c_char inside unsafe.
fn foo(x: ptr c_longlong) -> void {
    unsafe {
        while ((*x) != (0 as c_longlong)) {
            *x = 0;
            var zp: ptr c_char = (0 as usize) as ptr c_char;
            *zp = 0 as c_char;
        }
    }
}
