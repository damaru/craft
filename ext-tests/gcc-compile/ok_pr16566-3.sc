// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr16566-3.c
// tags: portable c89
// c-note: The flexible array tab[] is widened to [1]ptr S (only tab[0]
// c-note: is stored); struct S is defined after C. The comma ((void)1,
// c-note: x->c) discards 1 and is sequenced away; x->c is (*x).c.
struct C {
    i: i32,
    tab: [1]ptr S
}
struct S {
    c: C
}
fn foo(var x: ptr S) -> void {
    unsafe {
        (*x).c.tab[0] = null;
    }
}
