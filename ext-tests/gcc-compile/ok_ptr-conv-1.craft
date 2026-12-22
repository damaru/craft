// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ptr-conv-1.c
// tags: portable c89
// c-note: __PTRDIFF_TYPE__ is spelled isize; volatile is dropped.
// c-note: The pointer is cast ptr -> isize -> c_longlong in unsafe.
var a: c_longlong = 0;
fn f() -> void {
    var c: i32 = 1;
    var p: ptr i32 = (&c) as ptr i32;
    unsafe {
        a = (p as isize) as c_longlong;
        *p;
    }
}
