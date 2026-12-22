// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57877.c
// tags: portable c99 needs-libc
// c-note: the global pointer c starts null and is set in main
// c-note: inside unsafe (item-level borrowing of a var global is
// c-note: E401). The ptr parameter p2 is read through a local copy
// c-note: in unsafe, and the (*i == *p2) < p1 comparison is
// c-note: sequenced through an i32 0/1 value. var globals and
// c-note: pointer derefs are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: ptr i32 = null;
var e: i32 = 0;
var f: i32 = 6;
var g: i32 = 0;
var h: i32 = 0;
var d: c_short = 0;
fn foo(p1: c_ulonglong, p2: ptr i32) -> c_uchar {
    unsafe {
        var p2l: ptr i32 = p2;
        while (g <= 0) {
            var ip: ptr c_short = (&d) as ptr c_short;
            var jp: ptr i32 = (&e) as ptr i32;
            h = *c;
            *ip = h as c_short;
            var sn: i32 = *ip as i32;
            var pv: i32 = *p2l;
            var eqv: i32 = if (sn == pv) { 1 } else { 0 };
            var cmpv: i32 = if ((eqv as c_ulonglong) < p1) { 1 } else { 0 };
            *jp = cmpv;
            g += 1;
        }
        return (0 as c_uchar);
    }
}
fn main() -> i32 {
    unsafe {
        c = (&b) as ptr i32;
    }
    var ap: ptr i32 = null;
    var fv: i32 = 0;
    unsafe {
        ap = (&a) as ptr i32;
        fv = f;
    }
    foo((fv as c_ulonglong), ap);
    unsafe {
        if (e != 1) {
            abort();
        }
        return 0;
    }
}
