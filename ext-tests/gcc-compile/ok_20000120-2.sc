// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000120-2.c
// tags: portable c89 gcc-ext
// c-note: dg option -fgnu89-inline dropped; the duplicate gnu89 inline
// c-note: definition of odd collapses to the single definition below.
fn odd(i: i32) -> i32 {
    return i & 1;
}
fn foo(i: i32, j: i32) -> i32 {
    return odd(i + j);
}
