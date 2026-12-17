// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/cbrt.c
// tags: portable c89 needs-libc
// c-note: non-vax branch kept. The mode(SI) unsigned32 word type becomes
// c-note: u32; the double/word union punning is kept as a SafeC union,
// c-note: all field and element accesses inside unsafe, with n0 selecting
// c-note: the high word on this little-endian target. The file-scope float
// c-note: constants become locals (item-level float consts are rejected);
// c-note: the 0x80000000/0x7ff00000 masks are built by multiplication from
// c-note: i32-range literals.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union U_c { t: f64, pt: [2]u32 }
fn cbrtl(x: f64) -> f64 {
    var cv: f64 = 5.42857142857142815906e-01;
    var dv: f64 = -7.05306122448979611050e-01;
    var ev: f64 = 1.41428571428571436819e+00;
    var fv: f64 = 1.60714285714285720630e+00;
    var gv: f64 = 3.57142857142857150787e-01;
    var hx: c_long = 0 as c_long;
    var r: f64 = 0.0;
    var s: f64 = 0.0;
    var w: f64 = 0.0;
    var lt: f64 = 0.0;
    var sign: c_uint = 0 as c_uint;
    var ut: U_c = U_c { t: 1.0 };
    var ux: U_c = U_c { t: 0.0 };
    var n0: i32 = 0;
    unsafe {
        ut.t = 1.0;
        if (ut.pt[(0 as usize)] == (0 as u32)) {
            n0 = 1;
        }
        ut.t = 0.0;
        ux.t = x;
        hx = ux.pt[n0 as usize] as c_long;
    }
    var sb: c_long = (32768 as c_long) * (65536 as c_long);
    sign = (hx & sb) as c_uint;
    hx = hx ^ (sign as c_long);
    var hm: c_long = (32752 as c_long) * (65536 as c_long);
    if (hx >= hm) {
        return x + x;
    }
    unsafe {
        if ((hx | (ux.pt[(1 - n0) as usize] as c_long)) == (0 as c_long)) {
            return ux.t;
        }
        ux.pt[n0 as usize] = hx as u32;
    }
    if (hx < (0x100000 as c_long)) {
        unsafe {
            ut.pt[n0 as usize] = 0x43500000 as u32;
            ut.t = ut.t * x;
            ut.pt[n0 as usize] = (ut.pt[n0 as usize] / (3 as u32)) + (696219795 as u32);
        }
    } else {
        unsafe {
            ut.pt[n0 as usize] = ((hx / (3 as c_long)) as u32) + (715094163 as u32);
        }
    }
    unsafe {
        r = ut.t * ut.t / ux.t;
        s = cv + r * ut.t;
        ut.t = ut.t * (gv + fv / (s + ev + dv / s));
        ut.pt[(1 - n0) as usize] = 0 as u32;
        ut.pt[n0 as usize] = ut.pt[n0 as usize] + (1 as u32);
        s = ut.t * ut.t;
        r = ux.t / s;
        w = ut.t + ut.t;
        r = (r - ut.t) / (w + r);
        ut.t = ut.t + ut.t * r;
        ut.pt[n0 as usize] = ut.pt[n0 as usize] | (sign as u32);
        lt = ut.t;
    }
    lt = lt - (lt - (x / (lt * lt))) * 0.333333333333333333333;
    return lt;
}
fn main() -> i32 {
    if ((cbrtl(27.0) + 0.5) as i32 != 3) {
        abort();
    }
    exit(0);
    return 0;
}
