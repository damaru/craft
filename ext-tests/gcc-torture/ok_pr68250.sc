// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68250.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; fn2 parameter k is
// c-note: renamed k1 (it shadows the global k in C); logical operators
// c-note: producing int values are materialised as 0/1; i is
// c-note: zero-initialised.
extern "C" {
    fn abort() -> void;
}
var a: c_schar = 0;
var b: c_schar = 0;
var h: c_schar = 0;
var k: c_schar = 0;
var l: c_schar = 0;
var m: c_schar = 0;
var o: c_schar = 0;
var c: c_short = 0;
var d: c_short = 0;
var n: c_short = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var j: i32 = 0;
var q: i32 = 0;
fn fn1() -> void {
    unsafe {
        var p: i32 = if ((b as i32) != 0 || (a as i32) != 0) { 1 } else { 0 };
        var cond: i32 = if ((o as i32) > 0 || (d as i32) > (1 >> (o as i32))) { 1 } else { 0 };
        var val: i32 = if (cond != 0) { (d as i32) } else { ((d as i32) << (o as i32)) };
        n = val as c_short;
        while (j != 0) {
            var t1: i32 = if ((c as i32) < 0 || (m as i32) != 0 || ((c as i32) << p) != 0) { 1 } else { 0 };
            m = t1 as c_schar;
            j += 1;
        }
        l = (f + 1) as c_schar;
        while (f < 1) {
            k = ((h as i32) + 1) as c_schar;
            f = 1;
        }
    }
}
fn fn2(k1: i32) -> void {
    if (k1 != 1) {
        abort();
    }
}
fn main() -> i32 {
    unsafe {
        var i1: c_schar = 0;
        while (e < 1) {
            fn1();
            if (k != 0) {
                i1 = k;
            }
            if ((i1 as i32) > q) {
                g = 0;
            }
            e += 1;
        }
        fn2(k as i32);
        return 0;
    }
}
