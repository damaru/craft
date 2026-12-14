// source: refs/zig/test/c/math.zig
// tags: portable zig needs-libc
// c-note: std.c modf/rint wrappers modelled via hand externs on f64 (modf/rint need ptr out-param spelled (&x) as ptr f64); modff and modfl/rintl (c_longdouble) limbs dropped (no SafeC spelling); expect failures become return 1
extern "C" {
    fn modf(x: f64, iptr: ptr f64) -> f64;
    fn rint(x: f64) -> f64;
}

fn approx(a: f64, b: f64) -> bool {
    var d: f64 = a - b;
    if (d < 0.0) {
        d = 0.0 - d;
    }
    return d < 0.000001;
}

fn main() -> i32 {
    var ip: f64 = 0.0;
    var pip: ptr f64 = (&ip) as ptr f64;
    var frac: f64 = modf(1234.567, pip);
    if (!approx(frac, 0.567)) {
        return 1;
    }
    if (!approx(ip, 1234.0)) {
        return 1;
    }
    frac = modf(-1000.0, pip);
    if (frac != 0.0) {
        return 1;
    }
    if (ip != -1000.0) {
        return 1;
    }
    frac = modf(1000.0, pip);
    if (frac != 0.0) {
        return 1;
    }
    if (ip != 1000.0) {
        return 1;
    }
    if (rint(0.0) != 0.0) {
        return 1;
    }
    if (rint(42.2) != 42.0) {
        return 1;
    }
    if (rint(41.8) != 42.0) {
        return 1;
    }
    if (rint(-5.9) != -6.0) {
        return 1;
    }
    if (rint(-6.1) != -6.0) {
        return 1;
    }
    if (rint(5.0) != 5.0) {
        return 1;
    }
    if (rint(-10.0) != -10.0) {
        return 1;
    }
    if (rint(0.3) != 0.0) {
        return 1;
    }
    if (rint(2.5) != 2.0) {
        return 1;
    }
    if (rint(3.5) != 4.0) {
        return 1;
    }
    var large: f64 = 9007199254740992.0;
    if (rint(large) != large) {
        return 1;
    }
    if (rint(0.0 - large) != 0.0 - large) {
        return 1;
    }
    return 0;
}
