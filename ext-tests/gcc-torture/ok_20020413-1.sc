// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020413-1.c
// tags: portable c89 needs-libc
// c-note: long double has no SafeC spelling and becomes f64; test is a
// c-note: SafeC keyword so it is test_ld; eval is renamed ev because it
// c-note: shadows an enclosing declaration; post-increment i++ in the loop
// c-note: body is sequenced compare then increment; *ev write is unsafe.
use libc = cinclude("stdlib.h");
fn test_ld(val_arg: f64, ev: ptr i32) -> void {
    var val: f64 = val_arg;
    var tmp: f64 = 1.0;
    var i: i32 = 0;
    if (val < 0.0) {
        val = 0.0 - val;
    }
    if (val >= tmp) {
        while (tmp < val) {
            tmp *= 2.0;
            if (i >= 10) {
                libc.abort();
            }
            i += 1;
        }
    } else if (val != 0.0) {
        while (val < tmp) {
            tmp /= 2.0;
            if (i >= 10) {
                libc.abort();
            }
            i += 1;
        }
    }
    unsafe {
        *ev = i;
    }
}
fn main() -> i32 {
    var ev: i32 = 0;
    test_ld(3.0, (&ev) as ptr i32);
    test_ld(3.5, (&ev) as ptr i32);
    test_ld(4.0, (&ev) as ptr i32);
    test_ld(5.0, (&ev) as ptr i32);
    libc.exit(0);
    return 0;
}
