// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050215-1.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: extern __inline becomes plain fn; the duplicate plain
// c-note: definition of f2 (accepted under gnu89 inline rules) is
// c-note: dropped, keeping the inline body that calls f1.
fn f1() -> void { }
fn f2() -> void {
    f1();
}
