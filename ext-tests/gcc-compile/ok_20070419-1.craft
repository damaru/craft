// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070419-1.c
// tags: portable c89
// c-note: the comparison a <= ((void*)0) on an unsigned long is
// c-note: rewritten as a == 0.
struct S {
    l: c_long,
    m: ptr void
}
fn foo(x: ptr S) -> i32 {
    var a: c_ulong = 0;
    unsafe {
        a = (*x).l as c_ulong;
        if (a == 0) {
            (*x).m = null;
        }
    }
    return 0;
}
