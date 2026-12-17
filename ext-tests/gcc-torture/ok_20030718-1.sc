// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030718-1.c
// tags: portable c89
// c-note: static inline and the C prototype of temp are dropped; temp is
// c-note: defined before main and its body is empty.
fn temp() -> void {
}
fn main() -> i32 {
    temp();
    return 0;
}
