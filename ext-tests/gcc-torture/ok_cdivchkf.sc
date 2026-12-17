// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/cdivchkf.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: _Complex has no SafeC type: values become struct pairs (re, im)
// c-note: and the complex division is written out with the scaled
// c-note: (Smith) algorithm so extreme exponents do not overflow the
// c-note: denominator the way the naive formula would. __builtin_fabs(f)
// c-note: and __builtin_fmax become the plain fabv/fmaxv helpers; ilogb
// c-note: is declared in an extern block (not in c99.sc). Hexadecimal
// c-note: float constants become decimal literals. The min/mantissa
// c-note: constants resolve to their FLT values.
// c-note: The unused cr/ci locals are dropped.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn ilogb(x: f64) -> i32;
}
struct Cx { re: f32, im: f32 }
fn fabv(x: f32) -> f32 {
    if (x < 0.0 as f32) {
        return 0.0 as f32 - x;
    }
    return x;
}
fn fmaxv(a: f64, b: f64) -> f64 {
    if (a > b) {
        return a;
    }
    return b;
}
fn divc(a: Cx, b: Cx) -> Cx {
    var c: Cx = Cx { re: 0.0 as f32, im: 0.0 as f32 };
    var ratio: f32 = 0.0 as f32;
    var denom: f32 = 0.0 as f32;
    if (fabv(b.re) >= fabv(b.im)) {
        ratio = b.im / b.re;
        denom = b.re + b.im * ratio;
        c.re = (a.re + a.im * ratio) / denom;
        c.im = (a.im - a.re * ratio) / denom;
    } else {
        ratio = b.re / b.im;
        denom = b.re * ratio + b.im;
        c.re = (a.re * ratio + a.im) / denom;
        c.im = (a.im * ratio - a.re) / denom;
    }
    return c;
}
fn matchc(c: Cx, zv: Cx) -> i32 {
    var small: f32 = 1.1754943508222875e-38 as f32;
    var rz: f32 = zv.re;
    var iz: f32 = zv.im;
    var rc: f32 = c.re;
    var ic: f32 = c.im;
    var rerr: f32 = 0.0 as f32;
    var ierr: f32 = 0.0 as f32;
    var rmax: f64 = 0.0;
    var biterr: i32 = 0;
    if (fabv(rz) > small) {
        rerr = fabv(rz - rc) / fabv(rz);
    } else if (fabv(rz) == 0.0 as f32) {
        rerr = fabv(rc);
    } else {
        rerr = fabv(rz - rc) / small;
    }
    if (fabv(iz) > small) {
        ierr = fabv(iz - ic) / fabv(iz);
    } else if (fabv(iz) == 0.0 as f32) {
        ierr = fabv(ic);
    } else {
        ierr = fabv(iz - ic) / small;
    }
    rmax = fmaxv(rerr as f64, ierr as f64);
    if (rmax != 0.0) {
        biterr = ilogb(rmax) + 24 + 1;
    }
    if (biterr >= 6) {
        return 0;
    }
    return 1;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var xr: [4]f32 = [(9.581238119974504e-41 as f32), (-4.504272206270005e+36 as f32), (-7.874549763616091e-30 as f32), (2.802596928649634e-45 as f32)];
    var xi: [4]f32 = [(24636799993249790.0 as f32), (-3.1120054588620467e-18 as f32), (-1.961817850054744e-44 as f32), (1.011225140444227e-25 as f32)];
    var yr: [4]f32 = [(-2.7149453285529345e-36 as f32), (5.74532370373175e-44 as f32), (2.802596928649634e-45 as f32), (9.561983915773453e-7 as f32)];
    var yi: [4]f32 = [(4805807104.0 as f32), (-56.80457305908203 as f32), (-4.233128536145035e-28 as f32), (3.0172422777115213e-26 as f32)];
    var zr: [4]f32 = [(5126464.5 as f32), (-8.01996594135268e-11 as f32), (4.622123797290748e-17 as f32), (6.268023445208014e-39 as f32)];
    var zi: [4]f32 = [(-2.8960943647863146e-39 as f32), (-7.929418433243951e+34 as f32), (-0.018602197989821434 as f32), (1.0575474404687195e-19 as f32)];
    var av: Cx = Cx { re: 0.0 as f32, im: 0.0 as f32 };
    var bv: Cx = Cx { re: 0.0 as f32, im: 0.0 as f32 };
    var cv: Cx = Cx { re: 0.0 as f32, im: 0.0 as f32 };
    var zv: Cx = Cx { re: 0.0 as f32, im: 0.0 as f32 };
    var ok: i32 = 1;
    for (var i: i32 = 0; i < 4; i += 1) {
        av.re = xr[i as usize];
        av.im = xi[i as usize];
        bv.re = yr[i as usize];
        bv.im = yi[i as usize];
        zv.re = zr[i as usize];
        zv.im = zi[i as usize];
        cv = divc(av, bv);
        if (matchc(cv, zv) == 0) {
            ok = 0;
        }
    }
    if (ok == 0) {
        abort();
    }
    exit(0);
    return 0;
}
