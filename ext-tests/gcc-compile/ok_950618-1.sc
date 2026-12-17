// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950618-1.c
// tags: portable c89 gcc-ext
// c-note: __inline__ is dropped; f calls g before its definition
// c-note: (no declaration, as in C; the later definition resolves).
fn f() -> i32 {
    return g();
}
fn g() -> i32 {
    return f();
}
