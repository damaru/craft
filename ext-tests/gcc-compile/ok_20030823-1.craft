// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030823-1.c
// tags: portable c89
// c-note: the static local c becomes a file-scope var global
// c-note: c30, read and written in unsafe.
struct A_s {
    a: i32
}
var c30: i32 = 30;
fn foo(ap: ptr A_s) -> i32 {
    var x: i32 = 0;
    unsafe {
        (*ap).a = c30;
        x = (*ap).a;
    }
    return x;
}
