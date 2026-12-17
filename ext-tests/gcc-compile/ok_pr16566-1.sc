// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr16566-1.c
// tags: portable c89
// c-note: The flexible array tab[] is widened to [1]ptr S (only tab[0]
// c-note: is used); struct S is defined after C (pointer references to
// c-note: a later type resolve). The comma ((void)1, x->c) discards 1
// c-note: and is sequenced away; x->c is (*x).c inside unsafe.
struct C {
    i: i32,
    tab: [1]ptr S
}
struct S {
    c: C
}
fn foo(var x: ptr S) -> void {
    unsafe {
        var arg: ptr S = (*x).c.tab[0];
        foo(arg);
    }
}
