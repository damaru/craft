// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/divmod-2.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the LLONG_MIN/LLONG_MAX defines are built in main: lmax is
// c-note: (2^64 - 1) / 2 converted to c_longlong and lmin is 0 - lmax - 1.
// c-note: The noinline/noclone attributes are dropped and the volatile
// c-note: locals become plain locals.
extern "C" {
    fn abort() -> void;
}
fn mod_(a: c_longlong, b: c_longlong) -> c_longlong {
    return a % b;
}
fn divide(a: c_longlong, b: c_longlong) -> c_longlong {
    return a / b;
}
fn main() -> i32 {
    var umax: c_ulonglong = (0 as c_ulonglong) - (1 as c_ulonglong);
    var lmax: c_longlong = (umax / (2 as c_ulonglong)) as c_longlong;
    var lmin: c_longlong = (0 as c_longlong) - lmax - (1 as c_longlong);
    if (mod_(lmin, lmax) != (-1 as c_longlong)) { abort(); }
    if (mod_(lmin, (0 as c_longlong) - lmax) != (-1 as c_longlong)) { abort(); }
    if (mod_(lmin, lmin) != (0 as c_longlong)) { abort(); }
    if (mod_(lmax, lmin) != lmax) { abort(); }
    if (mod_(lmin, lmax - (1 as c_longlong)) != ((0 as c_longlong) - (2 as c_longlong))) { abort(); }
    if (mod_(lmin, lmin + (1 as c_longlong)) != (-1 as c_longlong)) { abort(); }
    if (divide(lmin, lmax) != (-1 as c_longlong)) { abort(); }
    if (divide(lmin, (0 as c_longlong) - lmax) != (1 as c_longlong)) { abort(); }
    if (divide(lmin, lmin) != (1 as c_longlong)) { abort(); }
    if (divide(lmax, lmin) != (0 as c_longlong)) { abort(); }
    return 0;
}
