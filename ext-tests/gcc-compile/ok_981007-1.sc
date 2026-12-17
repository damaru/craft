// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/981007-1.c
// tags: portable c89 needs-libc
// c-note: fabs and sqrt come from cinclude math.h. The ternaries are
// c-note: written as if/else assignments. The complex typedef is the
// c-note: struct tag complex.
use m = cinclude("math.h");
struct complex {
    re: f64,
    im: f64
}
fn setCom(r: f64, i: f64) -> complex {
    var ct: complex = complex { re: 0.0, im: 0.0 };
    var ar: f64 = m.fabs(r);
    if (ar < 1e-300) {
        ct.re = 0.0;
    } else {
        ct.re = r;
    }
    var ai: f64 = m.fabs(i);
    if (ai < 1e-300) {
        ct.im = 0.0;
    } else {
        ct.im = i;
    }
    return ct;
}
fn csqrt_crash(x: f64) -> complex {
    if (x >= 0.0) {
        return setCom(m.sqrt(x), 0.0);
    }
    return setCom(0.0, m.sqrt(0.0 - x));
}
