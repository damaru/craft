// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/stru.c
// tags: portable c89
// c-note: the struct tag foo is renamed foo_s (a struct tag
// c-note: and a function share one namespace in SafeC).
struct foo_s {
    a: i32,
    b: i32,
    c: i32
}
fn foo(a: ptr foo_s) -> void {
    unsafe {
        a[0] = a[1];
    }
}