// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3460_1.c
// tags: conformance c2y
// review: ok
// c-note: upstream is a FileCheck codegen test for the same double
// complex cases as n3460.c: test() stores eight _Complex double
// results (the CMPLX(0,inf) and CMPLX(2,3)*CMPLX(4,5) products and
// quotients). SafeC has no complex type, no tuples-as-values and
// nowhere to observe codegen from, so as in ok_n3460.sc a complex
// value is a struct of two f64 fields, __builtin_inf() is 1.0/0.0, and
// test() keeps its void signature computing the same eight values
// through cx_mul/cx_div helpers that implement the Annex G scalar
// short-circuits (no spurious Nan from 0*inf;
// conjugate-over-norm-squared for division); `test` is reserved in
// SafeC so the function is named testfn. The C file has no main, so
// main is added for run mode: it calls testfn() and then recomputes
// the same eight products to check each field, since testfn's locals
// cannot be observed. All eight CHECK cases are kept; only the LLVM
// IR expectations drop.
struct Cx34601 {
    re: f64,
    im: f64,
}

fn cx_mul(a: Cx34601, b: Cx34601) -> Cx34601 {
    var r: Cx34601 = Cx34601 { re: 0.0, im: 0.0 };
    if (b.im == 0.0) {
        r.re = a.re * b.re;
        r.im = a.im * b.re;
        return r;
    }
    if (a.im == 0.0) {
        r.re = a.re * b.re;
        r.im = a.re * b.im;
        return r;
    }
    r.re = a.re * b.re - a.im * b.im;
    r.im = a.re * b.im + a.im * b.re;
    return r;
}

fn cx_div(a: Cx34601, b: Cx34601) -> Cx34601 {
    var r: Cx34601 = Cx34601 { re: 0.0, im: 0.0 };
    if (b.im == 0.0) {
        r.re = a.re / b.re;
        r.im = a.im / b.re;
        return r;
    }
    var d: f64 = b.re * b.re + b.im * b.im;
    if (a.im == 0.0) {
        r.re = (a.re * b.re) / d;
        r.im = (0.0 - a.re * b.im) / d;
        return r;
    }
    r.re = (a.re * b.re + a.im * b.im) / d;
    r.im = (a.im * b.re - a.re * b.im) / d;
    return r;
}

fn chk(v: Cx34601, er: f64, ei: f64, bad: i32) -> i32 {
    var n: i32 = bad;
    if (v.re != er) { n += 1; }
    if (v.im != ei) { n += 1; }
    return n;
}

fn testfn() -> void {
    var inf: f64 = 1.0 / 0.0;
    var nz: f64 = 0.0;
    nz = 0.0 - nz;
    var a01: Cx34601 = Cx34601 { re: 0.0, im: inf };
    var two: Cx34601 = Cx34601 { re: 2.0, im: 0.0 };
    var ra: Cx34601 = cx_mul(a01, two);
    var b01: Cx34601 = Cx34601 { re: 0.0, im: 1.0 };
    var mzn: Cx34601 = Cx34601 { re: nz, im: 0.0 };
    var rb: Cx34601 = cx_mul(b01, mzn);
    var rc: Cx34601 = cx_div(a01, two);
    var c23: Cx34601 = Cx34601 { re: 2.0, im: 3.0 };
    var rd: Cx34601 = cx_mul(c23, two);
    var c24: Cx34601 = Cx34601 { re: 2.0, im: 4.0 };
    var re: Cx34601 = cx_div(c24, two);
    var c45: Cx34601 = Cx34601 { re: 4.0, im: 5.0 };
    var rf: Cx34601 = cx_mul(c23, c45);
    var rg: Cx34601 = cx_div(c23, c45);
    var re2: f64 = 2.0;
    var inv: Cx34601 = Cx34601 { re: re2, im: 0.0 };
    var rh: Cx34601 = cx_div(inv, c24);
    var sink: f64 = ra.re + rb.re + rc.re + rd.re + re.re + rf.re + rg.re + rh.re;
    sink = sink;
}

fn main() -> i32 {
    testfn();
    var bad: i32 = 0;
    var inf: f64 = 1.0 / 0.0;
    var nz: f64 = 0.0;
    nz = 0.0 - nz;
    var a01: Cx34601 = Cx34601 { re: 0.0, im: inf };
    var two: Cx34601 = Cx34601 { re: 2.0, im: 0.0 };
    bad = chk(cx_mul(a01, two), 0.0, inf, bad);
    var b01: Cx34601 = Cx34601 { re: 0.0, im: 1.0 };
    var mzn: Cx34601 = Cx34601 { re: nz, im: 0.0 };
    bad = chk(cx_mul(b01, mzn), nz, nz, bad);
    bad = chk(cx_div(a01, two), 0.0, inf, bad);
    var c23: Cx34601 = Cx34601 { re: 2.0, im: 3.0 };
    bad = chk(cx_mul(c23, two), 4.0, 6.0, bad);
    var c24: Cx34601 = Cx34601 { re: 2.0, im: 4.0 };
    bad = chk(cx_div(c24, two), 1.0, 2.0, bad);
    var c45: Cx34601 = Cx34601 { re: 4.0, im: 5.0 };
    bad = chk(cx_mul(c23, c45), 0.0 - 7.0, 22.0, bad);
    bad = chk(cx_div(c23, c45), 23.0 / 41.0, 2.0 / 41.0, bad);
    var re2: f64 = 2.0;
    var inv: Cx34601 = Cx34601 { re: re2, im: 0.0 };
    bad = chk(cx_div(inv, c24), 4.0 / 20.0, (0.0 - 8.0) / 20.0, bad);
    return bad;
}
