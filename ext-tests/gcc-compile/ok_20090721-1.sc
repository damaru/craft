// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20090721-1.c
// tags: portable c89 gcc-ext
// c-note: the dg -mfpmath=387 option is dropped (no SafeC spelling).
// c-note: union field accesses go through locals inside unsafe.
union u {
    d: f64,
    ll: c_longlong
}
fn f(x: f64, n: i32) -> i32 {
    var v: u = u { d: 0.0 };
    v.d = x;
    if (n >= 0) {
        unsafe {
            v.ll = v.ll << (63 as c_longlong);
        }
    } else {
        unsafe {
            v.ll = v.ll - ((1 as c_longlong) << ((0 - n) as c_longlong));
            v.ll = v.ll >> ((0 - n) as c_longlong);
        }
    }
    var r: c_longlong = 0;
    unsafe {
        r = v.ll;
    }
    return r as i32;
}
