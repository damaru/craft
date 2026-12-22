// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920817-1.c
// tags: portable c89 gcc-ext
// c-note: static inline is dropped (plain fn). K&R empty parameter
// c-note: lists normalised; implicit-int returns become i32. The
// c-note: v++ in the void function h is sequenced as an increment of
// c-note: the var global inside unsafe.
var v: i32 = 0;
fn f() -> i32 {
    return 0;
}
fn g() -> i32 {
    return f();
}
fn h() -> void {
    unsafe {
        v = v + 1;
    }
}
