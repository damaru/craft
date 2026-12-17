// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080704-1.c
// tags: portable c89 gcc-ext
// c-note: the dg -fpermissive line is dropped (a harness option).
// c-note: uint32_t is spelled c_uint. _Jv_ratio/_Jv_ulp are implicit
// c-note: int declarations in C; they are declared extern "C" by
// c-note: their uses (double in/out). _Jv_strtod_r itself is given
// c-note: an i32 return with return 0 added (implicit int in C, no
// c-note: return statement). goto ovfl is rewritten as continue in a
// c-note: while (true) loop whose head is the ovfl label target. The
// c-note: discarded pure arithmetic statement after the label is
// c-note: dropped (no side effects). Union field reads/writes are
// c-note: inside unsafe. Large hex constants are spelled decimal and
// c-note: built with c_uint casts.
union double_union {
    d: f64,
    i: [2]c_uint
}
struct _Jv_reent {
    _errno: i32
}
extern "C" {
    fn _Jv_ratio(delta: ptr double_union, bs: ptr double_union) -> f64;
    fn _Jv_ulp(x: f64) -> f64;
}
fn _Jv_strtod_r(ptr_val: ptr _Jv_reent, se: ptr ptr c_char) -> i32 {
    var bb2: i32 = 0;
    var sign: i32 = 0;
    var y: c_ulong = 0;
    var z: c_ulong = 0;
    var aadj: f64 = 0.0;
    var aadj1: f64 = 0.0;
    var adj: f64 = 0.0;
    var rv: double_union = double_union { d: 0.0 };
    var bs: ptr double_union = null;
    var delta: ptr double_union = null;
    while (true) {
        unsafe {
            (*ptr_val)._errno = 34;
        }
        aadj = _Jv_ratio(delta, bs);
        if (aadj <= 2.0) {
            if (aadj < 1.0) {
                aadj = 0.5;
            }
            aadj1 = -aadj;
        }
        var rd: f64 = 0.0;
        var cv: c_uint = 0;
        unsafe {
            rv.i[1] = rv.i[1] - ((53 as c_uint) * (1048576 as c_uint));
            rd = rv.d;
        }
        adj = aadj1 * _Jv_ulp(rd);
        unsafe {
            rv.d = rv.d + adj;
            cv = rv.i[1];
        }
        cv = cv & (2146435072 as c_uint);
        if (cv >= ((1048576 as c_uint) * (1994 as c_uint))) {
            continue;
        }
        break;
    }
    return 0;
}
