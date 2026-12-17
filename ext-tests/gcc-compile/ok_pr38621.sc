// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38621.c
// tags: portable c89
// c-note: field writes through p are inside unsafe.
struct s {
    a: [512]c_char,
    b: i32,
    c: i32,
}
fn foo(p: ptr s, m: i32, r: i32) -> c_longlong {
    if (r == m) {
        unsafe { (*p).b = 3; }
    }
    unsafe { (*p).c = 1; }
    return m as c_longlong;
}
