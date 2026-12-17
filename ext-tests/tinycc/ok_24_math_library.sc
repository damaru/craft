// source: refs/tinycc/tests/tests2/24_math_library.c
// tags: portable c89 needs-libc
// run: 0.119712
// run: 0.992809
// run: 0.120579
// run: 0.120290
// run: 1.450506
// run: 0.119429
// run: 0.120288
// run: 1.007209
// run: 0.119427
// run: 1.127497
// run: 0.120000
// run: -2.120264
// run: -0.920819
// run: 0.775357
// run: 0.346410
// run: 12.000000
// run: 13.000000
// run: 12.000000
// c-note: math functions absent from c99.sc are extern decls.
use io = cinclude("stdio.h");
use mth = cinclude("math.h");
extern "C" {
    fn sin(x: f64) -> f64;
    fn cos(x: f64) -> f64;
    fn tan(x: f64) -> f64;
    fn asin(x: f64) -> f64;
    fn acos(x: f64) -> f64;
    fn atan(x: f64) -> f64;
    fn sinh(x: f64) -> f64;
    fn cosh(x: f64) -> f64;
    fn tanh(x: f64) -> f64;
    fn exp(x: f64) -> f64;
    fn log(x: f64) -> f64;
    fn log10(x: f64) -> f64;
    fn round(x: f64) -> f64;
}
fn main() -> i32 {
    io.printf("%f\n", sin(0.12));
    io.printf("%f\n", cos(0.12));
    io.printf("%f\n", tan(0.12));
    io.printf("%f\n", asin(0.12));
    io.printf("%f\n", acos(0.12));
    io.printf("%f\n", atan(0.12));
    io.printf("%f\n", sinh(0.12));
    io.printf("%f\n", cosh(0.12));
    io.printf("%f\n", tanh(0.12));
    io.printf("%f\n", exp(0.12));
    io.printf("%f\n", mth.fabs(0.0 - 0.12));
    io.printf("%f\n", log(0.12));
    io.printf("%f\n", log10(0.12));
    io.printf("%f\n", mth.pow(0.12, 0.12));
    io.printf("%f\n", mth.sqrt(0.12));
    io.printf("%f\n", round(12.34));
    io.printf("%f\n", mth.ceil(12.34));
    io.printf("%f\n", mth.floor(12.34));
    return 0;
}
