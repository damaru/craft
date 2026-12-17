// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr41987.c
// tags: portable c99 gcc-ext
// c-note: _Complex TYPE becomes a (re, im) struct pair; the scalar
// c-note: division ylm / nbond becomes a per-type helper dividing both
// c-note: components. long double maps to the f64 pair. The integer
// c-note: instantiations (char/short/int/long/long long) use the i32
// c-note: pair (component widths are not preserved; this is a
// c-note: compile-only fragment and nbond is 0 in every instance).
struct cplx_f {
    re: f32,
    im: f32
}
struct cplx_d {
    re: f64,
    im: f64
}
struct cplx_i {
    re: i32,
    im: i32
}
fn divf(z: cplx_f, s: f32) -> cplx_f {
    var r: cplx_f = cplx_f { re: z.re / s, im: z.im / s };
    return r;
}
fn divd(z: cplx_d, s: f64) -> cplx_d {
    var r: cplx_d = cplx_d { re: z.re / s, im: z.im / s };
    return r;
}
fn divi(z: cplx_i, s: i32) -> cplx_i {
    var r: cplx_i = cplx_i { re: z.re / s, im: z.im / s };
    return r;
}
fn qparm_colvar() -> void {
    var yf: cplx_f = cplx_f { re: 0.0, im: 0.0 };
    var nf: f32 = 0.0;
    yf = divf(yf, nf);
    var yd: cplx_d = cplx_d { re: 0.0, im: 0.0 };
    var nd: f64 = 0.0;
    yd = divd(yd, nd);
    var yl: cplx_d = cplx_d { re: 0.0, im: 0.0 };
    var nl: f64 = 0.0;
    yl = divd(yl, nl);
    var yc: cplx_i = cplx_i { re: 0, im: 0 };
    var nc: i32 = 0;
    yc = divi(yc, nc);
    var ys: cplx_i = cplx_i { re: 0, im: 0 };
    var ns: i32 = 0;
    ys = divi(ys, ns);
    var yi: cplx_i = cplx_i { re: 0, im: 0 };
    var ni: i32 = 0;
    yi = divi(yi, ni);
    var ylo: cplx_i = cplx_i { re: 0, im: 0 };
    var nlo: i32 = 0;
    ylo = divi(ylo, nlo);
    var yll: cplx_i = cplx_i { re: 0, im: 0 };
    var nll: i32 = 0;
    yll = divi(yll, nll);
}
