// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/uns_tst.c
// tags: portable c89
// c-note: K&R definitions normalized; unsigned is c_uint. x is a
// c-note: var parameter because the body divides it in place.
fn a(c: c_uchar) -> i32 {
    var u: c_uint = c as c_uint;
    if ((u as i32) < 0) {
        return 1;
    } else {
        return 0;
    }
}
fn b(var x: c_uint, y: c_uint) -> i32 {
    x = x / y;
    if ((x as i32) < 0) {
        return 1;
    } else {
        return 0;
    }
}
