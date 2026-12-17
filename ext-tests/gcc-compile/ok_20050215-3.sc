// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20050215-3.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: extern __inline becomes plain fn; the duplicate plain
// c-note: definition of f2 (same body) is dropped.
var v: i32 = 0;
fn f0() -> void {
    unsafe {
        v += 1;
    }
}
fn f1() -> void {
    f0();
}
fn f4() -> void {
    f1();
}
fn f2() -> void {
    f1();
}
fn f3() -> void {
    f2();
}
