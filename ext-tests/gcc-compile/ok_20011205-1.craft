// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011205-1.c
// tags: portable c89 gcc-ext
// c-note: the empty-template asm ("" : "=r"(x) : "m"(x)) is dropped
// c-note: (outputs zero-initialised); the uninitialised x becomes 0.
fn foo() -> c_long {
    var x: c_long = 0;
    return x;
}
