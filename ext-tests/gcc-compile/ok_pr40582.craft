// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40582.c
// tags: portable c89
// c-note: the union field read u.a is inside unsafe.
struct A {
    q: ptr void,
    i: c_short
}
union U {
    p: ptr c_char,
    a: A
}
fn foo(u: U) -> A {
    var a: A = A {};
    unsafe {
        a = u.a;
    }
    return a;
}
