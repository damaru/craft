// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20021204-1.c
// tags: portable c89 gcc-ext
// c-note: the nested function q is flattened to a file-scope fn;
// c-note: extern inline t becomes a plain fn.
fn q() -> i32 {
    return 0;
}
fn t() -> i32 {
    return q();
}
fn foo() -> i32 {
    return t();
}
