// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr101437.c
// tags: portable c89 gcc-ext
// c-note: struct S holds only an unnamed 1-bit C bit-field, so it
// c-note: becomes an empty struct; volatile is dropped (no SafeC
// c-note: spelling).
struct S {
}
fn foo(p: ptr S) -> void {
    var s: S = S { };
    unsafe {
        *p = s;
    }
}
fn bar(p: ptr S) -> void {
    unsafe {
        *p;
    }
}
fn baz(p: ptr S) -> void {
    var s: S = S { };
    unsafe {
        s = *p;
    }
}
fn qux(p: ptr S, q: ptr S) -> void {
    unsafe {
        *p = *q;
    }
}
