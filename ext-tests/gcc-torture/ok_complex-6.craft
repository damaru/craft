// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/complex-6.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the TEST macro is expanded by hand for its five types.
// c-note: __complex__ types become struct pairs (re, im); long double maps
// c-note: to f64; ~x (conjugate) becomes (re, -im) and complex equality is
// c-note: componentwise. printf comes from cinclude stdio.h. The e global
// c-note: is named ge and its accesses are inside unsafe.
use io = cinclude("stdio.h");
struct CxFl { re: f32, im: f32 }
struct CxDb { re: f64, im: f64 }
struct CxLd { re: f64, im: f64 }
struct CxIn { re: i32, im: i32 }
struct CxLo { re: c_long, im: c_long }
var ge: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn ctest_float(x: CxFl) -> CxFl {
    return CxFl { re: x.re, im: 0.0 as f32 - x.im };
}
fn test_float() -> void {
    var x: CxFl = CxFl { re: 1.0 as f32, im: 2.0 as f32 };
    var res: CxFl = ctest_float(x);
    if (res.re != 1.0 as f32 || res.im != 0.0 as f32 - 2.0 as f32) {
        io.printf("test_float failed\n");
        unsafe {
            ge += 1;
        }
    }
}
fn ctest_double(x: CxDb) -> CxDb {
    return CxDb { re: x.re, im: 0.0 - x.im };
}
fn test_double() -> void {
    var x: CxDb = CxDb { re: 1.0, im: 2.0 };
    var res: CxDb = ctest_double(x);
    if (res.re != 1.0 || res.im != 0.0 - 2.0) {
        io.printf("test_double failed\n");
        unsafe {
            ge += 1;
        }
    }
}
fn ctest_long_double(x: CxLd) -> CxLd {
    return CxLd { re: x.re, im: 0.0 - x.im };
}
fn test_long_double() -> void {
    var x: CxLd = CxLd { re: 1.0, im: 2.0 };
    var res: CxLd = ctest_long_double(x);
    if (res.re != 1.0 || res.im != 0.0 - 2.0) {
        io.printf("test_long_double failed\n");
        unsafe {
            ge += 1;
        }
    }
}
fn ctest_int(x: CxIn) -> CxIn {
    return CxIn { re: x.re, im: 0 - x.im };
}
fn test_int() -> void {
    var x: CxIn = CxIn { re: 1, im: 2 };
    var res: CxIn = ctest_int(x);
    if (res.re != 1 || res.im != -2) {
        io.printf("test_int failed\n");
        unsafe {
            ge += 1;
        }
    }
}
fn ctest_long_int(x: CxLo) -> CxLo {
    return CxLo { re: x.re, im: (0 as c_long) - x.im };
}
fn test_long_int() -> void {
    var x: CxLo = CxLo { re: 1 as c_long, im: 2 as c_long };
    var res: CxLo = ctest_long_int(x);
    if (res.re != 1 as c_long || res.im != (0 as c_long) - 2 as c_long) {
        io.printf("test_long_int failed\n");
        unsafe {
            ge += 1;
        }
    }
}
fn main() -> i32 {
    unsafe {
        ge = 0;
    }
    test_float();
    test_double();
    test_long_double();
    test_int();
    test_long_int();
    var ev: i32 = 0;
    unsafe {
        ev = ge;
    }
    if (ev != 0) {
        abort();
    }
    return 0;
}
