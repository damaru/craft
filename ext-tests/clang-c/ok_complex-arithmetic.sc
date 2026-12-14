// source: refs/rust/src/llvm-project/clang/test/Sema/complex-arithmetic.c
// tags: sema
// review: ok
// c-note: upstream is -verify=no-diag (windows div-precision run warns once)
// checking compile-time _Complex arithmetic via _Static_assert APPROX_EQ in
// fns a..f: complex op complex, complex op scalar both orders, for float/
// double/int complex. SafeC has no complex types, imaginary literals,
// _Static_assert or fabs macro, so each value is an f64 (re, im) pair and
// each op+check is fused into a helper (cadd_chk etc.) returning 1 on
// mismatch beyond 1e-3 (APPROX_EQ tolerance widened). Passing an array
// out-param fails (params immutable, E003) so helpers return the count.
// Division uses (ac+bd)/(c*c+d*d), (bc-ad)/(c*c+d*d); fn b's integer
// complex division additionally truncates each component toward zero as C
// int division does ((8+30i)/(4+5i) = 182/41, 80/41 truncates to 4+1i,
// upstream's expectation; cdivi_chk fuses that truncation). Scalar =
// (s, 0). Float/double/int widths collapse to f64. main added (C has none).
fn approx(got: f64, want: f64) -> i32 {
    if (got - want > 0.001) { return 1; }
    if (want - got > 0.001) { return 1; }
    return 0;
}

fn cadd_chk(ar: f64, ai: f64, br: f64, bi: f64, wr: f64, wi: f64) -> i32 {
    return approx(ar + br, wr) + approx(ai + bi, wi);
}

fn csub_chk(ar: f64, ai: f64, br: f64, bi: f64, wr: f64, wi: f64) -> i32 {
    return approx(ar - br, wr) + approx(ai - bi, wi);
}

fn cmul_chk(ar: f64, ai: f64, br: f64, bi: f64, wr: f64, wi: f64) -> i32 {
    return approx(ar * br - ai * bi, wr) + approx(ar * bi + ai * br, wi);
}

fn cdiv_chk(ar: f64, ai: f64, br: f64, bi: f64, wr: f64, wi: f64) -> i32 {
    var dn: f64 = br * br + bi * bi;
    return approx((ar * br + ai * bi) / dn, wr) + approx((ai * br - ar * bi) / dn, wi);
}

fn cdivi_chk(ar: f64, ai: f64, br: f64, bi: f64, wr: f64, wi: f64) -> i32 {
    var dn: f64 = br * br + bi * bi;
    var qr: i32 = ((ar * br + ai * bi) / dn) as i32;
    var qi: i32 = ((ai * br - ar * bi) / dn) as i32;
    var bad: i32 = 0;
    if (qr as f64 != wr) { bad += 1; }
    if (qi as f64 != wi) { bad += 1; }
    return bad;
}

fn a() -> i32 {
    var bad: i32 = 0;
    bad += cadd_chk(2.0, 3.0, 4.0, 5.0, 6.0, 8.0);
    bad += csub_chk(2.0, 3.0, 4.0, 5.0, -2.0, -2.0);
    bad += cmul_chk(2.0, 3.0, 4.0, 5.0, -7.0, 22.0);
    bad += cdiv_chk(2.0, 3.0, 4.0, 5.0, 0.5609, 0.0487);
    bad += cadd_chk(2.0, 3.0, 4.0, 5.0, 6.0, 8.0);
    bad += csub_chk(2.0, 3.0, 4.0, 5.0, -2.0, -2.0);
    bad += cmul_chk(2.0, 3.0, 4.0, 5.0, -7.0, 22.0);
    bad += cdiv_chk(2.0, 3.0, 4.0, 5.0, 0.5609, 0.0487);
    return bad;
}

fn b() -> i32 {
    var bad: i32 = 0;
    bad += cadd_chk(2.0, 3.0, 4.0, 5.0, 6.0, 8.0);
    bad += csub_chk(2.0, 3.0, 4.0, 5.0, -2.0, -2.0);
    bad += cmul_chk(2.0, 3.0, 4.0, 5.0, -7.0, 22.0);
    bad += cdivi_chk(8.0, 30.0, 4.0, 5.0, 4.0, 1.0);
    return bad;
}

fn c() -> i32 {
    var bad: i32 = 0;
    bad += cadd_chk(2.0, 4.0, 3.0, 0.0, 5.0, 4.0);
    bad += csub_chk(2.0, 4.0, 3.0, 0.0, -1.0, 4.0);
    bad += cmul_chk(2.0, 4.0, 3.0, 0.0, 6.0, 12.0);
    bad += cdiv_chk(2.0, 4.0, 2.0, 0.0, 1.0, 2.0);
    bad += cadd_chk(3.0, 0.0, 2.0, 4.0, 5.0, 4.0);
    bad += csub_chk(3.0, 0.0, 2.0, 4.0, 1.0, -4.0);
    bad += cmul_chk(3.0, 0.0, 2.0, 4.0, 6.0, 12.0);
    bad += cdiv_chk(3.0, 0.0, 2.0, 4.0, 0.3, -0.6);
    bad += cadd_chk(2.0, 4.0, 3.0, 0.0, 5.0, 4.0);
    bad += csub_chk(2.0, 4.0, 3.0, 0.0, -1.0, 4.0);
    bad += cmul_chk(2.0, 4.0, 3.0, 0.0, 6.0, 12.0);
    bad += cdiv_chk(2.0, 4.0, 2.0, 0.0, 1.0, 2.0);
    bad += cadd_chk(3.0, 0.0, 2.0, 4.0, 5.0, 4.0);
    bad += csub_chk(3.0, 0.0, 2.0, 4.0, 1.0, -4.0);
    bad += cmul_chk(3.0, 0.0, 2.0, 4.0, 6.0, 12.0);
    bad += cdiv_chk(3.0, 0.0, 2.0, 4.0, 0.3, -0.6);
    return bad;
}

fn d() -> i32 {
    var bad: i32 = 0;
    bad += cadd_chk(2.0, 4.0, 3.0, 0.0, 5.0, 4.0);
    bad += csub_chk(2.0, 4.0, 3.0, 0.0, -1.0, 4.0);
    bad += cmul_chk(2.0, 4.0, 3.0, 0.0, 6.0, 12.0);
    bad += cdiv_chk(2.0, 4.0, 2.0, 0.0, 1.0, 2.0);
    bad += cadd_chk(3.0, 0.0, 2.0, 4.0, 5.0, 4.0);
    bad += csub_chk(3.0, 0.0, 2.0, 4.0, 1.0, -4.0);
    bad += cmul_chk(3.0, 0.0, 2.0, 4.0, 6.0, 12.0);
    bad += cdiv_chk(20.0, 0.0, 2.0, 4.0, 2.0, -4.0);
    return bad;
}

fn e() -> i32 {
    var bad: i32 = 0;
    bad += cadd_chk(2.0, 4.0, 3.0, 0.0, 5.0, 4.0);
    bad += csub_chk(2.0, 4.0, 3.0, 0.0, -1.0, 4.0);
    bad += cmul_chk(2.0, 4.0, 3.0, 0.0, 6.0, 12.0);
    bad += cdiv_chk(2.0, 4.0, 2.0, 0.0, 1.0, 2.0);
    bad += cadd_chk(3.0, 0.0, 2.0, 4.0, 5.0, 4.0);
    bad += csub_chk(3.0, 0.0, 2.0, 4.0, 1.0, -4.0);
    bad += cmul_chk(3.0, 0.0, 2.0, 4.0, 6.0, 12.0);
    bad += cdiv_chk(3.0, 0.0, 2.0, 4.0, 0.3, -0.6);
    bad += cadd_chk(2.0, 4.0, 3.0, 0.0, 5.0, 4.0);
    bad += csub_chk(2.0, 4.0, 3.0, 0.0, -1.0, 4.0);
    bad += cmul_chk(2.0, 4.0, 3.0, 0.0, 6.0, 12.0);
    bad += cdiv_chk(2.0, 4.0, 2.0, 0.0, 1.0, 2.0);
    bad += cadd_chk(3.0, 0.0, 2.0, 4.0, 5.0, 4.0);
    bad += csub_chk(3.0, 0.0, 2.0, 4.0, 1.0, -4.0);
    bad += cmul_chk(3.0, 0.0, 2.0, 4.0, 6.0, 12.0);
    bad += cdiv_chk(3.0, 0.0, 2.0, 4.0, 0.3, -0.6);
    return bad;
}

fn f() -> i32 {
    var bad: i32 = 0;
    bad += cadd_chk(2.0, 4.0, 3.0, 0.0, 5.0, 4.0);
    bad += csub_chk(2.0, 4.0, 3.0, 0.0, -1.0, 4.0);
    bad += cmul_chk(2.0, 4.0, 3.0, 0.0, 6.0, 12.0);
    bad += cdiv_chk(2.0, 4.0, 2.0, 0.0, 1.0, 2.0);
    bad += cadd_chk(3.0, 0.0, 2.0, 4.0, 5.0, 4.0);
    bad += csub_chk(3.0, 0.0, 2.0, 4.0, 1.0, -4.0);
    bad += cmul_chk(3.0, 0.0, 2.0, 4.0, 6.0, 12.0);
    bad += cdiv_chk(3.0, 0.0, 2.0, 4.0, 0.3, -0.6);
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += a();
    bad += b();
    bad += c();
    bad += d();
    bad += e();
    bad += f();
    return bad;
}
