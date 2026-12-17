// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58970-1.c
// tags: portable c89 gcc-ext
// c-note: the 1-bit field b becomes a plain i32 field (only the
// c-note: assignment of 0 is observed, which the mask would not
// c-note: change). The parameter s is renamed sptr. The field
// c-note: write through the pointer is inside unsafe.
struct T {
    b: i32
}
struct S {
    t: [1]T
}
fn foo(x: i32, sptr: ptr S) -> void {
    if (x == (0 - 1)) {
        unsafe {
            (*sptr).t[x as usize].b = 0;
        }
    }
}
