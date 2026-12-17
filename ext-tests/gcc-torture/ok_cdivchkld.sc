// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/cdivchkld.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: _Complex has no SafeC type: values become struct pairs (re, im)
// c-note: and the complex division is written out with the scaled
// c-note: (Smith) algorithm so extreme exponents do not overflow the
// c-note: denominator the way the naive formula would. __builtin_fabs(f)
// c-note: and __builtin_fmax become the plain fabv/fmaxv helpers; ilogb
// c-note: is declared in an extern block (not in c99.sc). Hexadecimal
// c-note: float constants become decimal literals. The min/mantissa
// c-note: constants resolve under the LDBL_MAX_EXP < 2048 branch kept
// c-note: by hand, with long double mapped to f64 and ilogbl to ilogb;
// c-note: the unused cr/ci locals are dropped.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn ilogb(x: f64) -> i32;
}
struct Cx { re: f64, im: f64 }
fn fabv(x: f64) -> f64 {
    if (x < 0.0) {
        return 0.0 - x;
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
    var c: Cx = Cx { re: 0.0, im: 0.0 };
    var ratio: f64 = 0.0;
    var denom: f64 = 0.0;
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
    var small: f64 = 2.2250738585072014e-308;
    var rz: f64 = zv.re;
    var iz: f64 = zv.im;
    var rc: f64 = c.re;
    var ic: f64 = c.im;
    var rerr: f64 = 0.0;
    var ierr: f64 = 0.0;
    var rmax: f64 = 0.0;
    var biterr: i32 = 0;
    if (fabv(rz) > small) {
        rerr = fabv(rz - rc) / fabv(rz);
    } else if (fabv(rz) == 0.0) {
        rerr = fabv(rc);
    } else {
        rerr = fabv(rz - rc) / small;
    }
    if (fabv(iz) > small) {
        ierr = fabv(iz - ic) / fabv(iz);
    } else if (fabv(iz) == 0.0) {
        ierr = fabv(ic);
    } else {
        ierr = fabv(iz - ic) / small;
    }
    rmax = fmaxv(rerr as f64, ierr as f64);
    if (rmax != 0.0) {
        biterr = ilogb(rmax) + 53 + 1;
    }
    if (biterr >= 6) {
        return 0;
    }
    return 1;
}
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var xr: [4]f64 = [-1.017994275552461e+196, -5.430696708380446e-94, 2.7145609571069825e-255, 2.443834694637524e-107];
    var xi: [4]f64 = [-2.5607383719382696e-259, -1.2397852669982252e+252, -5.672043466295459e-301, 3.1948023434154536e-300];
    var yr: [4]f64 = [-6.697527783114136e+73, 3.110263742881604e+221, 2.6795023324744937e-247, -3.472957412525019e-7];
    var yi: [4]f64 = [-1.793943547682846e-303, -5.589820987206732e-99, -2.9886939071934462e-176, 1.0979393370331336e-220];
    var zr: [4]f64 = [1.5199552857683348e+122, 7.163906938658808e-290, 1.8978335160531145e-125, -7.036753994805626e-101];
    var zi: [4]f64 = [-4.071224586100494e-255, -3.986109762671079e+30, 9.082766724867151e-80, 0.0];
    var av: Cx = Cx { re: 0.0, im: 0.0 };
    var bv: Cx = Cx { re: 0.0, im: 0.0 };
    var cv: Cx = Cx { re: 0.0, im: 0.0 };
    var zv: Cx = Cx { re: 0.0, im: 0.0 };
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
