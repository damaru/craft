// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20161123-1.c
// tags: portable c89
// c-note: long double has no SafeC spelling and becomes f64. The
// c-note: anonymous union gets the name ld_u; its d[1] element is
// c-note: read inside unsafe.
union ld_u {
    ld: f64,
    d: [2]f64
}
fn f(x: f64) -> f64 {
    var u: ld_u = ld_u { ld: 0.0 };
    u.ld = x;
    var rv: f64 = 0.0;
    unsafe {
        rv = u.d[1];
    }
    return rv;
}
