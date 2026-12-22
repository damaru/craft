// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20070827-1.c
// tags: portable c89
// c-note: q[0]/q[1] reads, *p++ and pointer stepping are inside unsafe;
// c-note: *p++ is sequenced as store then step. b is a var parameter
// c-note: because the body xors it. 0xff is spelled 255.
fn foo(var p: ptr c_uint, q: ptr i32, w: c_uint, var b: c_uint) -> i32 {
    var mask: i32 = 0;
    var q0: i32 = 0;
    var q1: i32 = 0;
    unsafe {
        q0 = q[0 as usize];
        q1 = q[1 as usize];
    }
    if (q0 < q1) {
        mask = 255;
    } else {
        mask = 0;
    }
    for (var i: c_uint = 0; (8 as c_uint) * i < w; i += 1) {
        b = b ^ (mask as c_uint);
        unsafe {
            *p = b;
            p = p + 1;
        }
    }
    return 0;
}
