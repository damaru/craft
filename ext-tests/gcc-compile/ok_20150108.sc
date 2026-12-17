// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20150108.c
// tags: portable c89
// c-note: all file-scope variables become var globals, read and
// c-note: written inside unsafe through locals (the loop re-reads x
// c-note: each iteration). ~0 is written as 0 - 1.
var a: [10]c_longlong = [0, ..];
var b: c_longlong = 0;
var c: c_longlong = 0;
var d: c_longlong = 0;
var k: c_longlong = 0;
var m: c_longlong = 0;
var n: c_longlong = 0;
var o: c_longlong = 0;
var p: c_longlong = 0;
var q: c_longlong = 0;
var r: c_longlong = 0;
var s: c_longlong = 0;
var t: c_longlong = 0;
var u: c_longlong = 0;
var v: c_longlong = 0;
var w: c_longlong = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var i: i32 = 0;
var j: i32 = 0;
var l: i32 = 0;
var x: i32 = 0;
fn fn1() -> i32 {
    while (true) {
        var xv: i32 = 0;
        unsafe {
            xv = x;
        }
        if (xv == 0) {
            break;
        }
        if ((xv & 1) != 0) {
            var hv: i32 = 0;
            var gv: i32 = 0;
            unsafe {
                hv = h;
                gv = g;
                s = (hv | gv) as c_longlong;
            }
        } else {
            var fv: i32 = 0;
            var ev: i32 = 0;
            unsafe {
                fv = f;
                ev = e;
                s = (fv | ev) as c_longlong;
            }
        }
        unsafe {
            x = x + 1;
        }
    }
    unsafe {
        l = 0 - 1;
        m = (1 as c_longlong) | k;
        n = i as c_longlong;
        o = j as c_longlong;
        p = (f | e) as c_longlong;
        q = (h | g) as c_longlong;
        w = d | c | a[1];
        t = c;
        v = b | c;
        u = v;
        r = b | a[4];
    }
    var rv: i32 = 0;
    unsafe {
        rv = e;
    }
    return rv;
}
