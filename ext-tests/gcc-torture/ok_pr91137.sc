// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr91137.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline dropped; all global array/scalar accesses in
// c-note: fn2 and main are inside unsafe; *g in f goes through a
// c-note: local pointer copy.
extern "C" {
    fn abort() -> void;
}
var a: c_longlong = 0 as c_longlong;
var b: c_uint = 0 as c_uint;
var c: [70]i32 = [0, ..];
var d: [70][70]i32 = [[0, ..], ..];
var e: i32 = 0;
fn f(g: ptr c_longlong, p2: i32) -> void {
    var gp: ptr c_longlong = g;
    unsafe {
        *gp = p2 as c_longlong;
    }
}
fn fn2() -> void {
    unsafe {
        for (var j: i32 = 0; j < 70; j += 1) {
            for (var i: i32 = 0; i < 70; i += 1) {
                if (b != (0 as c_uint)) {
                    c[i] = 0;
                }
                for (var l: i32 = 0; l < 70; l += 1) {
                    d[i][1] = d[l][i];
                }
            }
            for (var k: i32 = 0; k < 70; k += 1) {
                e = c[0];
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        b = 5 as c_uint;
        for (var j: i32 = 0; j < 70; j += 1) {
            c[j] = 2075593088;
        }
    }
    fn2();
    var ev: i32 = 0;
    var ap: ptr c_longlong = null;
    unsafe {
        ev = e;
        ap = (&a) as ptr c_longlong;
    }
    f(ap, ev);
    var av: c_longlong = 0 as c_longlong;
    unsafe {
        av = a;
    }
    if (av != (0 as c_longlong)) {
        abort();
    }
    return 0;
}
