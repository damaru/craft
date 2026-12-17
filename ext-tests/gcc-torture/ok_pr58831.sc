// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58831.c
// tags: portable c89 needs-libc gcc-ext
// c-note: <assert.h> is not in the cinclude set, so assert(r) is
// c-note: resolved by hand to an explicit null check aborting via
// c-note: abort(). The noinline/noclone attributes are dropped.
// c-note: ptr parameters are read through local copies in unsafe
// c-note: (a ptr parameter binding is immutable). var globals and
// c-note: pointer derefs are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: ptr i32 = null;
var c: i32 = 0;
var d: i32 = 0;
var f: i32 = 0;
var i: ptr ptr i32 = null;
var p: i32 = 0;
var q: i32 = 0;
var r: ptr i32 = null;
var o: c_short = 0;
var j: c_short = 0;
fn fn1(p1: ptr i32, p2: ptr ptr i32) -> i32 {
    unsafe {
        var p1l: ptr i32 = p1;
        var p2l: ptr ptr i32 = p2;
        var ev: ptr ptr i32 = (&b) as ptr ptr i32;
        while (p != 0) {
            *p1l = 1;
            p += 1;
        }
        var dp: ptr i32 = (&d) as ptr i32;
        *ev = dp;
        *p2l = dp;
        if (r == null) {
            abort();
        }
        return c;
    }
}
fn fn2() -> ptr ptr i32 {
    unsafe {
        f = 0;
        while (f != 42) {
            var gg: [3]ptr i32 = [null, null, null];
            o = 0;
            while (o != (0 as c_short)) {
                var hh: [1]ptr ptr i32 = [(&gg[2]) as ptr ptr i32];
                var hv: ptr ptr i32 = hh[0];
                if (hv == null) {
                    o = (o - (1 as c_short)) as c_short;
                }
            }
            f += 1;
        }
        return (&r) as ptr ptr i32;
    }
}
fn main() -> i32 {
    unsafe {
        i = fn2();
        var bv: ptr i32 = b;
        fn1(bv, i);
        return 0;
    }
}
