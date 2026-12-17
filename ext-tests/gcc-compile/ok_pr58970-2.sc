// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58970-2.c
// tags: portable c89 gcc-ext
// c-note: the 8-bit and 1-bit char fields become plain c_char
// c-note: fields (only the assignment of 0 to b is observed,
// c-note: which the mask would not change). The parameter s is
// c-note: renamed sptr. The field write through the pointer is
// c-note: inside unsafe.
struct T {
    a: c_char,
    b: c_char
}
struct S {
    x: c_char,
    t: [1]T
}
fn foo(x: i32, sptr: ptr S) -> void {
    if (x == (0 - 1)) {
        unsafe {
            (*sptr).t[x as usize].b = 0;
        }
    }
}
