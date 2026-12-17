// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921012-2.c
// tags: portable c89
struct foo {
    a: i32,
    b: i32,
    c: i32
}
fn f(a: ptr foo, b: ptr foo) -> void {
    unsafe {
        *a = *b;
    }
}
