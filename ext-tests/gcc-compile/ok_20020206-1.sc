// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020206-1.c
// tags: portable c89
// c-note: the typedef struct becomes struct A_s. The field read through
// c-note: x is inside unsafe; the ternary becomes an if/else.
struct A_s {
    a: c_uchar
}
fn foo(x: ptr A_s) -> c_uint {
    var b: [2]c_uchar = [0, 0];
    var c: c_uchar = 0;
    var xa: c_uchar = 0;
    unsafe {
        xa = (*x).a;
    }
    if (xa != (0 as c_uchar)) {
        c = b[1];
    } else {
        c = b[0];
    }
    return c as c_uint;
}
