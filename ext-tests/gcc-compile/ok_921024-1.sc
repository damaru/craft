// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921024-1.c
// tags: portable c89
// c-note: the unspecified parameters are implicit int; the
// c-note: integer-to-pointer casts and dereferences are inside
// c-note: unsafe. g has implicit int return; return 0 added.
fn f(s: i32, r: i32) -> c_longlong {
    unsafe {
        return *(((s + r) as c_long) as ptr c_longlong);
    }
}
fn g(s: i32, r: i32) -> i32 {
    unsafe {
        *(((s + r) as c_long) as ptr c_longlong) = 0;
    }
    return 0;
}
