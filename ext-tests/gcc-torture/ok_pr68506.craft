// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68506.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static file-scope variables become var globals; assignments
// c-note: embedded in expressions are sequenced into temporaries in
// c-note: evaluation order; logical operators producing int values
// c-note: are materialised as 0/1; fn2 shift is done in i32.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var m: i32 = 0;
var n: i32 = 0;
var o: i32 = 0;
var p: i32 = 0;
var s: i32 = 0;
var u: i32 = 0;
var i: i32 = 0;
var c: c_char = 0;
var q: c_char = 0;
var y: c_char = 0;
var d: c_short = 0;
var e: c_uchar = 0;
var f: i32 = 0;
var h: i32 = 0;
var g: c_short = 0;
var r: c_short = 0;
var v: c_short = 0;
var t: c_uint = 0;
fn fn1(p1: i32) -> i32 {
    unsafe {
        return if (a != 0) { p1 } else { p1 + a };
    }
}
fn fn2(p1: c_uchar, p2: i32) -> c_uchar {
    return if (p2 >= 2) { p1 } else { (((p1 as i32) >> p2) as c_uchar) };
}
fn fn3() -> c_short {
    unsafe {
        var w: i32 = 0;
        var x: i32 = 0;
        while (p < 31) {
            var lc: i32 = if ((c as i32) != 0) { 1 } else { 0 };
            var eq: i32 = if (lc == (c as i32)) { 1 } else { 0 };
            s = fn1((c as i32) | eq);
            var tv: c_uchar = fn2(s as c_uchar, x);
            t = tv as c_uint;
            var dv: c_short = t as c_short;
            d = dv;
            m = dv as i32;
            var eqp: i32 = if (m == p) { 1 } else { 0 };
            o = eqp;
            var le: i32 = if (eqp <= 4) { 1 } else { 0 };
            var negu: c_uint = (0 as c_uint) - (le as c_uint);
            var res: i32 = if ((((c as i32) as c_uint) > negu) && n != 0) { 1 } else { 0 };
            c = res as c_char;
            v = ((0 - (c as i32)) as c_short);
            y = 1;
            while (y != 0) {
                e = if ((v as i32) == 1) { (1 as c_uchar) } else { (0 as c_uchar) };
                y = (((y as i32) + 1) as c_char);
            }
            d = 0;
            while (h != 2) {
                while (true) {
                    if (m == 0) {
                        abort();
                    }
                    r = ((7 - f) as c_short);
                    var xr: i32 = i | (r as i32);
                    e = xr as c_uchar;
                    x = e as i32;
                    q = ((u * (g as i32)) as c_char);
                    w = if (b == (q as i32)) { 1 } else { 0 };
                    if (w != 0) {
                        break;
                    }
                }
                break;
            }
            p += 1;
        }
        return (x as c_short);
    }
}
fn main() -> i32 {
    fn3();
    return 0;
}
