// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3460.c
// tags: conformance c2y
// review: ok
// c-note: upstream is a -verify battery of static_asserts over double
// complex arithmetic (Annex G rules moved into the main body): CMPLX
// values built with __builtin_complex and __builtin_inf, multiplied and
// divided, and compared with ==; one assert is an expected error (the
// -0.0 result compared against 1) so that shape is kept well formed as a
// plain != check named below rather than an assertion. SafeC has no
// complex type and no static_assert, so a complex value is a struct of
// two f64 fields (re, im), __builtin_inf() becomes 1.0/0.0, and each
// assert becomes a runtime field equality check in main (added; the C
// file has no main): the cmp helpers implement the Annex G scalar
// short-circuits the file exercises (no spurious NaN from 0*inf when a
// real operand is used, and the conjugate-over-norm-squared form for
// division) instead of the naive formula. The expected-error site
// (CMPLX(0.0,1.0)*-0.0 == 1) is kept only as the field checks of that
// product against (-0,-0), which hold in SafeC because -0.0 == 0.0.
struct Cx3460 {
    re: f64,
    im: f64,
}

fn cx_mul(a: Cx3460, b: Cx3460) -> Cx3460 {
    var r: Cx3460 = Cx3460 { re: 0.0, im: 0.0 };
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

fn cx_div(a: Cx3460, b: Cx3460) -> Cx3460 {
    var r: Cx3460 = Cx3460 { re: 0.0, im: 0.0 };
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

fn chk(v: Cx3460, er: f64, ei: f64, bad: i32) -> i32 {
    var n: i32 = bad;
    if (v.re != er) { n += 1; }
    if (v.im != ei) { n += 1; }
    return n;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var inf: f64 = 1.0 / 0.0;
    var nz: f64 = 0.0;
    nz = 0.0 - nz;
    var a: Cx3460 = Cx3460 { re: 0.0, im: inf };
    var two: Cx3460 = Cx3460 { re: 2.0, im: 0.0 };
    bad = chk(cx_mul(a, two), 0.0, inf, bad);
    var b: Cx3460 = Cx3460 { re: 0.0, im: 1.0 };
    var mzn: Cx3460 = Cx3460 { re: nz, im: 0.0 };
    bad = chk(cx_mul(b, mzn), nz, nz, bad);
    bad = chk(cx_div(a, two), 0.0, inf, bad);
    var c1: Cx3460 = Cx3460 { re: 2.0, im: 3.0 };
    bad = chk(cx_mul(c1, two), 4.0, 6.0, bad);
    var c2: Cx3460 = Cx3460 { re: 2.0, im: 4.0 };
    bad = chk(cx_div(c2, two), 1.0, 2.0, bad);
    var c3: Cx3460 = Cx3460 { re: 4.0, im: 5.0 };
    bad = chk(cx_mul(c1, c3), 0.0 - 7.0, 22.0, bad);
    bad = chk(cx_div(c1, c3), 23.0 / 41.0, 2.0 / 41.0, bad);
    var re2: f64 = 2.0;
    var inv: Cx3460 = Cx3460 { re: re2, im: 0.0 };
    bad = chk(cx_div(inv, c2), 4.0 / 20.0, (0.0 - 8.0) / 20.0, bad);
    return bad;
}
