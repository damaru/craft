// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57876.c
// tags: portable c99 needs-libc
// c-note: global pointers d/g start null and are set in main
// c-note: (d = &c at item level would be E401), with d set inside
// c-note: unsafe in main; the uninitialized int l becomes 0. The
// c-note: (h == 0) < k comparison is sequenced through an i32
// c-note: 0/1 value. var globals and pointer derefs are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 1;
var c: i32 = 0;
var d: ptr i32 = null;
var f: i32 = 0;
var g: ptr i32 = null;
var h: i32 = 0;
var j: i32 = 0;
var e: i32 = 0;
fn main() -> i32 {
    unsafe {
        d = (&c) as ptr i32;
        var ii: i32 = 0;
        while (ii < 2) {
            var k: c_longlong = b as c_longlong;
            var l: i32 = 0;
            f = 0;
            while (f < 8) {
                var m: ptr i32 = (&e) as ptr i32;
                j = *d;
                h = (a * j) - 1;
                var hnz: i32 = if (h == 0) { 1 } else { 0 };
                var cmpv: i32 = if ((hnz as c_longlong) < k) { 1 } else { 0 };
                *m = cmpv;
                g = (&l) as ptr i32;
                f += 1;
            }
            ii += 1;
        }
        if (e != 1) {
            abort();
        }
        return 0;
    }
}
