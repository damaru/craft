// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020106-1.c
// tags: portable c89
// c-note: K&R foo() becomes fn foo() -> i32. The extern Y becomes a
// c-note: var global Y (a single definition); Y++ is sequenced as read
// c-note: then increment inside unsafe.
var Y: c_longlong = 0;
fn foo() -> i32 {
    var yold: c_longlong = 0;
    unsafe {
        yold = Y;
        Y = Y + 1;
    }
    if ((0 as c_longlong) > yold) {
        return 1;
    }
    return 0;
}
