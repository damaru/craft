// source: refs/tinycc/tests/tests2/22_floating_point.c
// tags: portable c89 needs-libc needs-cpp
// run: 69.119995 -631.327881 
// run: 69.12 -631.328
// run: 69.120000 -631.327870
// run: 69.119995 -44.439999 700.665222 0.217330
// run: 69.12 -44.44 700.665 0.21733
// run: 69.120000 -44.440000 700.665200 0.217330
// run: 69.119995 -44.439999 700.665222 0.217330
// run: 69.12 -44.44 700.665 0.21733
// run: 69.120000 -44.440000 700.665200 0.217330
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 0 1 1 0 1 0
// run: 69.119995 69.12 69.120000
// run: 69.119995 69.12 69.120000
// run: -44.439999 -44.44 -44.440000
// run: -44.439999 -44.44 -44.440000
// run: 700.665222 700.665 700.665200
// run: 700.665222 700.665 700.665200
// run: 0.217330 0.21733 0.217330
// run: 0.217330 0.21733 0.217330
// run: 12.340000 12.34 12.340000
// run: -12.340000 -12.34 -12.340000
// run: 2.000000
// run: 0.909297
// c-note: long double maps to f64 and %Lf is kept as in C (f). The
// c-note: __i386__ branches resolve to the non-i386 lines. test is
// c-note: renamed test_fn (reserved word).
use io = cinclude("stdio.h");
extern "C" {
    fn sin(x: f64) -> f64;
}
const fd: f32 = 0.0;
const f1: f32 = 12.34;
const f2: f32 = 56.78;
const d1: f64 = 12.34;
const d2: f64 = 56.78;
const ld1: f64 = 12.34;
const ld2: f64 = 56.78;
const tf: f32 = 12.34 + 56.78 - (12.34 * 56.78) + (12.34 / 56.78);
const td: f64 = 12.34 + 56.78 - (12.34 * 56.78) + (12.34 / 56.78);
const tld: f64 = 12.34 + 56.78 - (12.34 * 56.78) + (12.34 / 56.78);
fn test_fn() -> i32 {
    if (fd < (5.5 as f32)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var e1: i32 = ((-1.0 == 0.0)) as i32;
    var e2: i32 = ((-1.0 != 0.0)) as i32;
    var e3: i32 = ((-1.0 < 0.0)) as i32;
    var e4: i32 = ((-1.0 >= 0.0)) as i32;
    var e5: i32 = ((-1.0 <= 0.0)) as i32;
    var e6: i32 = ((-1.0 > 0.0)) as i32;
    if (test_fn() == 0) {
    }
    var af: f32 = (12.34 as f32) + (56.78 as f32);
    var ad: f64 = 12.34 + 56.78;
    var ald: f64 = 12.34 + 56.78;
    io.printf("%f %f \n", af, tf);
    io.printf("%g %g\n", ad, td);
    io.printf("%Lf %Lf\n", ald, tld);
    io.printf("%f %f %f %f\n", (12.34 as f32) + (56.78 as f32), (12.34 as f32) - (56.78 as f32), (12.34 as f32) * (56.78 as f32), (12.34 as f32) / (56.78 as f32));
    io.printf("%g %g %g %g\n", 12.34 + 56.78, 12.34 - 56.78, 12.34 * 56.78, 12.34 / 56.78);
    io.printf("%Lf %Lf %Lf %Lf\n", 12.34 + 56.78, 12.34 - 56.78, 12.34 * 56.78, 12.34 / 56.78);
    io.printf("%f %f %f %f\n", f1 + f2, f1 - f2, f1 * f2, f1 / f2);
    io.printf("%g %g %g %g\n", d1 + d2, d1 - d2, d1 * d2, d1 / d2);
    io.printf("%Lf %Lf %Lf %Lf\n", ld1 + ld2, ld1 - ld2, ld1 * ld2, ld1 / ld2);
    io.printf("%d %d %d %d %d %d\n", (12.34 < 56.78) as i32, (12.34 <= 56.78) as i32, (12.34 == 56.78) as i32, (12.34 >= 56.78) as i32, (12.34 > 56.78) as i32, (12.34 != 56.78) as i32);
    io.printf("%d %d %d %d %d %d\n", (12.34 < 12.34) as i32, (12.34 <= 12.34) as i32, (12.34 == 12.34) as i32, (12.34 >= 12.34) as i32, (12.34 > 12.34) as i32, (12.34 != 12.34) as i32);
    io.printf("%d %d %d %d %d %d\n", (56.78 < 12.34) as i32, (56.78 <= 12.34) as i32, (56.78 == 12.34) as i32, (56.78 >= 12.34) as i32, (56.78 > 12.34) as i32, (56.78 != 12.34) as i32);
    io.printf("%d %d %d %d %d %d\n", (12.34 < 56.78) as i32, (12.34 <= 56.78) as i32, (12.34 == 56.78) as i32, (12.34 >= 56.78) as i32, (12.34 > 56.78) as i32, (12.34 != 56.78) as i32);
    io.printf("%d %d %d %d %d %d\n", (12.34 < 12.34) as i32, (12.34 <= 12.34) as i32, (12.34 == 12.34) as i32, (12.34 >= 12.34) as i32, (12.34 > 12.34) as i32, (12.34 != 12.34) as i32);
    io.printf("%d %d %d %d %d %d\n", (56.78 < 12.34) as i32, (56.78 <= 12.34) as i32, (56.78 == 12.34) as i32, (56.78 >= 12.34) as i32, (56.78 > 12.34) as i32, (56.78 != 12.34) as i32);
    io.printf("%d %d %d %d %d %d\n", (12.34 < 56.78) as i32, (12.34 <= 56.78) as i32, (12.34 == 56.78) as i32, (12.34 >= 56.78) as i32, (12.34 > 56.78) as i32, (12.34 != 56.78) as i32);
    io.printf("%d %d %d %d %d %d\n", (12.34 < 12.34) as i32, (12.34 <= 12.34) as i32, (12.34 == 12.34) as i32, (12.34 >= 12.34) as i32, (12.34 > 12.34) as i32, (12.34 != 12.34) as i32);
    io.printf("%d %d %d %d %d %d\n", (56.78 < 12.34) as i32, (56.78 <= 12.34) as i32, (56.78 == 12.34) as i32, (56.78 >= 12.34) as i32, (56.78 > 12.34) as i32, (56.78 != 12.34) as i32);
    io.printf("%d %d %d %d %d %d\n", (f1 < f2) as i32, (f1 <= f2) as i32, (f1 == f2) as i32, (f1 >= f2) as i32, (f1 > f2) as i32, (f1 != f2) as i32);
    io.printf("%d %d %d %d %d %d\n", (f1 < f1) as i32, (f1 <= f1) as i32, (f1 == f1) as i32, (f1 >= f1) as i32, (f1 > f1) as i32, (f1 != f1) as i32);
    io.printf("%d %d %d %d %d %d\n", (f2 < f1) as i32, (f2 <= f1) as i32, (f2 == f1) as i32, (f2 >= f1) as i32, (f2 > f1) as i32, (f2 != f1) as i32);
    io.printf("%d %d %d %d %d %d\n", (d1 < d2) as i32, (d1 <= d2) as i32, (d1 == d2) as i32, (d1 >= d2) as i32, (d1 > d2) as i32, (d1 != d2) as i32);
    io.printf("%d %d %d %d %d %d\n", (d1 < d1) as i32, (d1 <= d1) as i32, (d1 == d1) as i32, (d1 >= d1) as i32, (d1 > d1) as i32, (d1 != d1) as i32);
    io.printf("%d %d %d %d %d %d\n", (d2 < d1) as i32, (d2 <= d1) as i32, (d2 == d1) as i32, (d2 >= d1) as i32, (d2 > d1) as i32, (d2 != d1) as i32);
    io.printf("%d %d %d %d %d %d\n", (ld1 < ld2) as i32, (ld1 <= ld2) as i32, (ld1 == ld2) as i32, (ld1 >= ld2) as i32, (ld1 > ld2) as i32, (ld1 != ld2) as i32);
    io.printf("%d %d %d %d %d %d\n", (ld1 < ld1) as i32, (ld1 <= ld1) as i32, (ld1 == ld1) as i32, (ld1 >= ld1) as i32, (ld1 > ld1) as i32, (ld1 != ld1) as i32);
    io.printf("%d %d %d %d %d %d\n", (ld2 < ld1) as i32, (ld2 <= ld1) as i32, (ld2 == ld1) as i32, (ld2 >= ld1) as i32, (ld2 > ld1) as i32, (ld2 != ld1) as i32);
    io.printf("%d %d %d %d %d %d\n", e1, e2, e3, e4, e5, e6);
    af = 12.34 as f32;
    ad = 12.34;
    ald = 12.34;
    af += 56.78 as f32;
    ad += 56.78;
    ald += 56.78;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = f1;
    ad = d1;
    ald = ld1;
    af += f2;
    ad += d2;
    ald += ld2;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = 12.34 as f32;
    ad = 12.34;
    ald = 12.34;
    af -= 56.78 as f32;
    ad -= 56.78;
    ald -= 56.78;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = f1;
    ad = d1;
    ald = ld1;
    af -= f2;
    ad -= d2;
    ald -= ld2;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = 12.34 as f32;
    ad = 12.34;
    ald = 12.34;
    af *= 56.78 as f32;
    ad *= 56.78;
    ald *= 56.78;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = f1;
    ad = d1;
    ald = ld1;
    af *= f2;
    ad *= d2;
    ald *= ld2;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = 12.34 as f32;
    ad = 12.34;
    ald = 12.34;
    af /= 56.78 as f32;
    ad /= 56.78;
    ald /= 56.78;
    io.printf("%f %g %Lf\n", af, ad, ald);
    af = f1;
    ad = d1;
    ald = ld1;
    af /= f2;
    ad /= d2;
    ald /= ld2;
    io.printf("%f %g %Lf\n", af, ad, ald);
    io.printf("%f %g %Lf\n", 12.34 as f32, 12.34, 12.34);
    io.printf("%f %g %Lf\n", (0.0 as f32) - (12.34 as f32), 0.0 - 12.34, 0.0 - 12.34);
    af = 2 as f32;
    io.printf("%f\n", af);
    io.printf("%f\n", sin(2.0));
    return 0;
}
