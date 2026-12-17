// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr81556.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; constants above i32 max are composed
// c-note: from 16-bit chunks (E313) (b, c, e are var globals so their chunk
// c-note: initializers are evaluated at runtime);
// c-note: the _Bool local is a bool converted to c_ulonglong for the
// c-note: bitwise expression; globals are in unsafe.
var b: c_ulonglong = ((((47151 as c_ulonglong) * (65536 as c_ulonglong) + (63292 as c_ulonglong)) * (65536 as c_ulonglong) + (23554 as c_ulonglong)) * (65536 as c_ulonglong) + (1433 as c_ulonglong));
var c: c_ulonglong = ((((54504 as c_ulonglong) * (65536 as c_ulonglong) + (6279 as c_ulonglong)) * (65536 as c_ulonglong) + (13218 as c_ulonglong)) * (65536 as c_ulonglong) + (40334 as c_ulonglong));
var e: c_ulonglong = ((((62071 as c_ulonglong) * (65536 as c_ulonglong) + (29048 as c_ulonglong)) * (65536 as c_ulonglong) + (18249 as c_ulonglong)) * (65536 as c_ulonglong) + (62251 as c_ulonglong));
var d: c_ulonglong = 2 as c_ulonglong;
var f: c_ulonglong = 1 as c_ulonglong;
var g: c_ulonglong = 0 as c_ulonglong;
var h: c_ulonglong = 0 as c_ulonglong;
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        var ab: bool = (d > (1 as c_ulonglong));
        var sh: i32 = (((d > (1 as c_ulonglong)) as i32) << 9);
        g = f % (sh as c_ulonglong);
        var au: c_ulonglong = (ab as i32) as c_ulonglong;
        h = au & (e & (au & b & c));
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (g != 1 as c_ulonglong || h != 0 as c_ulonglong) {
            abort();
        }
    }
    return 0;
}
