// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20140212-1.c
// tags: portable c89 needs-libc
// c-note: locals always initialized; char arithmetic is done in i32 and
// c-note: converted back to c_char; accesses to the var globals and the
// c-note: ~g + (long long)e && 1 expression are sequenced inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 1;
var e: i32 = 0;
var f: i32 = 1;
var g: c_char = 0;
var h: i32 = 0;
var i: i32 = 0;
var k: i32 = 0;
var j: c_char = 0;
extern "C" {
    fn abort() -> void;
}
fn fn1() -> void {
    unsafe {
        var l: i32 = 0;
        e = 0;
        c = 0;
        while (true) {
            k = ((a != 0) && (b != 0)) as i32;
            j = ((k * 54) as c_char);
            g = ((j as i32) * 147) as c_char;
            var t1: c_longlong = (~(g as i32)) as c_longlong + (e as c_longlong);
            l = ((t1 != 0) && (1 != 0)) as i32;
            if (d != 0) {
                c = l;
            } else {
                h = (l * 9) as i32;
                i = h;
            }
            if (f != 0) {
                return;
            }
        }
    }
}
fn main() -> i32 {
    fn1();
    unsafe {
        if (c != 1) {
            abort();
        }
    }
    return 0;
}
