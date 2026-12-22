// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr92618.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: noipa dropped; the __m128i/__m128d vector typedefs are
// c-note: rewritten as struct pairs VI/VD of two lanes (the vector
// c-note: stores through may_alias casts become lane assignments to
// c-note: the global arrays barr/darr); static cnt counters become
// c-note: file-scope vars; the size guard branch is taken.
extern "C" {
    fn abort() -> void;
}
struct VI { x: c_longlong, y: c_longlong }
struct VD { x: f64, y: f64 }
var barr: [4]c_ulonglong = [0, ..];
var darr: [4]f64 = [0.0, ..];
var cnt_i: i32 = 0;
var cnt_d: f64 = 0.0;
fn bar() -> VI {
    var cv: i32 = 0;
    unsafe {
        cnt_i += 2;
        cv = cnt_i;
    }
    return VI { x: cv as c_longlong, y: (cv + 1) as c_longlong };
}
fn qux() -> VD {
    var cv: f64 = 0.0;
    unsafe {
        cnt_d += 2.0;
        cv = cnt_d;
    }
    return VD { x: cv, y: cv + 1.0 };
}
fn foo(x: ptr c_ulonglong) -> void {
    var xp: ptr c_ulonglong = x;
    var c1: VI = bar();
    var c2: VI = bar();
    unsafe {
        barr[0] = c1.x as c_ulonglong;
        barr[1] = c1.y as c_ulonglong;
        barr[2] = c2.x as c_ulonglong;
        barr[3] = c2.y as c_ulonglong;
        *xp = barr[0] + barr[1] + barr[2] + barr[3];
    }
}
fn baz(x: ptr f64) -> void {
    var xp: ptr f64 = x;
    var c1: VD = qux();
    var c2: VD = qux();
    unsafe {
        darr[0] = c1.x;
        darr[1] = c1.y;
        darr[2] = c2.x;
        darr[3] = c2.y;
        *xp = darr[0] + darr[1] + darr[2] + darr[3];
    }
}
fn main() -> i32 {
    var c: c_ulonglong = 0 as c_ulonglong;
    foo((&c) as ptr c_ulonglong);
    if (c != (14 as c_ulonglong)) {
        abort();
    }
    var d: f64 = 0.0;
    baz((&d) as ptr f64);
    if (d != 14.0) {
        abort();
    }
    return 0;
}
