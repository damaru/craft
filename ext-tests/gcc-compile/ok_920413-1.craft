// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920413-1.c
// tags: portable c89
// c-note: Union accesses are inside unsafe. Shift assignments are
// c-note: spelled out; the shift counts are c_longlong values. The
// c-note: c_longlong result is truncated to the i32 return type.
union uu {
    d: f64,
    ll: c_longlong
}
fn f(x: f64, n: i32) -> i32 {
    var v: uu = uu { d: 0.0 };
    v.d = x;
    var r: c_longlong = 0;
    unsafe {
        if (n >= 0) {
            v.ll = v.ll << 63;
        } else {
            var s: c_longlong = (0 - n) as c_longlong;
            v.ll = (1 as c_longlong) << s;
            v.ll = v.ll >> s;
        }
        r = v.ll;
    }
    return r as i32;
}
