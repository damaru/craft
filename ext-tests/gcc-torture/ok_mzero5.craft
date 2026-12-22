// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/mzero5.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_memcmp becomes an extern memcmp declaration and
// c-note: !! becomes an i32 1/0 result; sizeof(double) is the literal 8.
// c-note: The static zero becomes a zero-initialised var global whose
// c-note: address is taken inside unsafe.
extern "C" {
    fn abort() -> void;
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
var zero_g: f64 = 0.0;
fn negzero_check(d: f64) -> i32 {
    if (d == 0.0) {
        var r: c_int = 0 as c_int;
        unsafe {
            r = memcmp((&zero_g) as ptr const void, (&d) as ptr const void, 8 as usize);
        }
        if (r != (0 as c_int)) {
            return 1;
        }
    }
    return 0;
}
fn sub(d: f64, e: f64) -> i32 {
    if (d == 0.0 && e == 0.0 && negzero_check(d) == 0 && negzero_check(e) == 0) {
        return 1;
    } else {
        return 0;
    }
}
fn main() -> i32 {
    var minus_zero: f64 = -0.0;
    var zz: f64 = 0.0;
    if (sub(minus_zero, zz) != 0) {
        abort();
    }
    return 0;
}
