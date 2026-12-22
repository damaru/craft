// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr105984.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_mul_overflow_p(4, (unsigned char) ~c, 0) is
// c-note: rewritten with an i64 product range check (the third
// c-note: operand 0 makes the result type int); the global g
// c-note: becomes g_g, updated in unsafe.
var g_g: c_ulonglong = 0 as c_ulonglong;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(c: c_uchar) -> c_ulonglong {
    var oc: c_uchar = (~c) as c_uchar;
    var ovi: i32 = 0;
    var p: i64 = (4 as i64) * (oc as i64);
    if (p > 2147483647 || p < (0 - 2147483647) - 1) {
        ovi = 1;
    }
    unsafe {
        g_g = g_g - (ovi as c_ulonglong);
    }
    var gv: c_ulonglong = 0 as c_ulonglong;
    unsafe {
        gv = g_g;
    }
    return gv;
}
fn main() -> i32 {
    var x: c_ulonglong = foo_fn(1 as c_uchar);
    if (x != (0 as c_ulonglong)) {
        abort();
    }
    return 0;
}
