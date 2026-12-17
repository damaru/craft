// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070906-1.c
// tags: portable c89
// c-note: the dereference *p and the cast back to ptr ptr Bar are inside
// c-note: unsafe; the recursive call is as in C.
struct Bar {
    i: [8]i32
}
fn foo(p: ptr ptr Bar) -> Bar {
    var q: ptr ptr Bar = null;
    unsafe {
        q = (*p) as ptr ptr Bar;
    }
    return foo(q);
}
