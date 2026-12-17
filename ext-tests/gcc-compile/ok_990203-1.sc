// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990203-1.c
// tags: portable c89
// c-note: K&R float f is normalised to a typed f32 parameter renamed
// c-note: fv (f would shadow the function name). The pointer cast of
// c-note: &fv and the masked read are inside unsafe. The
// c-note: 0x7ff0000000000000 mask is composed by multiplies because
// c-note: the literal exceeds i32 max (E313).
fn f(fv: f32) -> i32 {
    var mask: c_longlong = 2047 as c_longlong;
    mask = mask * (1048576 as c_longlong);
    mask = mask * (65536 as c_longlong);
    mask = mask * (65536 as c_longlong);
    var ip: ptr c_longlong = null;
    unsafe {
        ip = ((&fv) as ptr f32) as ptr c_longlong;
    }
    var v: c_longlong = 0;
    unsafe {
        v = *ip;
    }
    if ((v & mask) != mask) {
        return 1;
    }
    return 0;
}
