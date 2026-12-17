// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930506-1.c
// tags: portable c89
// c-note: the K&R double parameter is typed and is a var
// c-note: parameter because the body subtracts from it. The
// c-note: (unsigned) b conversion truncates through c_uint first
// c-note: and is then widened to c_ulonglong; the return value is
// c-note: cast back to c_longlong.
fn f(var a: f64) -> c_longlong {
    var b: f64 = 0.0;
    var v: c_ulonglong = 0;
    b = a / 2.0;
    var vt: c_uint = b as c_uint;
    v = vt as c_ulonglong;
    a = a - (v as f64);
    return v as c_longlong;
}
