// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/990107-1.c
// tags: portable c89
// c-note: K&R d is normalised to a typed f64 parameter. The
// c-note: pointer cast of &d and the masked read are inside unsafe.
// c-note: The 0x7ff0000000000000 mask is composed by multiplies
// c-note: because the literal exceeds i32 max (E313).
fn java_double_finite(d: f64) -> i32 {
    var mask: c_longlong = 2047 as c_longlong;
    mask = mask * (1048576 as c_longlong);
    mask = mask * (65536 as c_longlong);
    mask = mask * (65536 as c_longlong);
    var ip: ptr c_longlong = null;
    unsafe {
        ip = ((&d) as ptr f64) as ptr c_longlong;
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
