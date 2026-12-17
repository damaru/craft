// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/950921-1.c
// tags: portable c89
// c-note: the anonymous local union is named union_u and moved to
// c-note: file scope; the union field writes and read are inside
// c-note: unsafe.
union union_u {
    c: c_schar,
    d: f64
}
fn f() -> i32 {
    var u: union_u = union_u { c: 0 };
    var rv: c_schar = 0;
    unsafe {
        u.c = 1 as c_schar;
        u.c = 1 as c_schar;
        rv = u.c;
    }
    return rv as i32;
}
