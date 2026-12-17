// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/struct-ret-1.c
// tags: portable c89 needs-libc
// c-note: sprintf/strcpy/strcmp come from cinclude stdio.h/string.h
// c-note: with the format as a named str const (raw_ptr in unsafe);
// c-note: struct-valued fns and the fn-pointer fp (file-scope var of
// c-note: fn type = f) are kept; var globals (float fields cannot be
// c-note: item consts) are copied out inside unsafe before calls, and
// c-note: the local static xr becomes a file-scope var. The unused
// c-note: globals c1/c3/c4/c5/d1/d2/d4-d9/X1-X3 are kept as written;
// c-note: c3/c4 wraps are spelled with 0 - n arithmetic.
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct B { d: f64, i: [3]i32 }
struct X { c: [33]c_char, c1: c_char }
var out_g: [100]c_char = [0 as c_char, ..];
var c1g: c_char = 'a' as c_char;
var c2g: c_char = 127 as c_char;
var c3g: c_char = (0 - 128) as c_char;
var c4g: c_char = (0 - 1) as c_char;
var c5g: c_char = (0 - 1) as c_char;
var d1g: f64 = 0.1;
var d2g: f64 = 0.2;
var d3g: f64 = 0.3;
var d4g: f64 = 0.4;
var d5g: f64 = 0.5;
var d6g: f64 = 0.6;
var d7g: f64 = 0.7;
var d8g: f64 = 0.8;
var d9g: f64 = 0.9;
var B1: B = B { d: 0.1, i: [1, 2, 3] };
var B2: B = B { d: 0.2, i: [5, 4, 3] };
var X1: X = X { c: ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 'k' as c_char, 'l' as c_char, 'm' as c_char, 'n' as c_char, 'o' as c_char, 'p' as c_char, 'q' as c_char, 'r' as c_char, 's' as c_char, 't' as c_char, 'u' as c_char, 'v' as c_char, 'w' as c_char, 'x' as c_char, 'y' as c_char, 'z' as c_char, 'A' as c_char, 'B' as c_char, 'C' as c_char, 'D' as c_char, 'E' as c_char, 'F' as c_char, 0 as c_char], c1: 'G' as c_char };
var X2: X = X { c: ['1' as c_char, '2' as c_char, '3' as c_char, 0 as c_char, ..], c1: '9' as c_char };
var X3: X = X { c: ['r' as c_char, 'e' as c_char, 't' as c_char, 'u' as c_char, 'r' as c_char, 'n' as c_char, '-' as c_char, 'r' as c_char, 'e' as c_char, 't' as c_char, 'u' as c_char, 'r' as c_char, 'n' as c_char, '-' as c_char, 'r' as c_char, 'e' as c_char, 't' as c_char, 'u' as c_char, 'r' as c_char, 'n' as c_char, 0 as c_char, ..], c1: 'R' as c_char };
var xr_g: X = X { c: ['r' as c_char, 'e' as c_char, 't' as c_char, 'u' as c_char, 'r' as c_char, 'n' as c_char, ' ' as c_char, 'v' as c_char, 'a' as c_char, 'l' as c_char, 0 as c_char, ..], c1: 'R' as c_char };
const fmt_str: str = "X f(B,char,double,B):({%g,{%d,%d,%d}},'%c',%g,{%g,{%d,%d,%d}})";
fn f(a: B, b: c_char, c: f64, d: B) -> X {
    var r: X = X { c: [0 as c_char, ..], c1: 0 as c_char };
    unsafe {
        r = xr_g;
    }
    r.c1 = b;
    unsafe {
        io.sprintf((&out_g[0]) as ptr c_char, raw_ptr(fmt_str) as ptr const c_char, a.d, a.i[0] as c_int, a.i[1] as c_int, a.i[2] as c_int, b as c_int, c, d.d, d.i[0] as c_int, d.i[1] as c_int, d.i[2] as c_int);
    }
    return r;
}
var fp: (B, c_char, f64, B) -> X = f;
fn main() -> i32 {
    var Xr: X = X { c: [0 as c_char, ..], c1: 0 as c_char };
    var tmp: [100]c_char = [0 as c_char, ..];
    unsafe {
        var b1: B = B1;
        var b2: B = B2;
        var cv: c_char = c2g;
        var dv: f64 = d3g;
        Xr = f(b1, cv, dv, b2);
        cs.strcpy((&tmp[0]) as ptr c_char, (&out_g[0]) as ptr const c_char);
    }
    Xr.c[0] = 0 as c_char;
    Xr.c1 = 0 as c_char;
    unsafe {
        var b1w: B = B1;
        var b2w: B = B2;
        var cvw: c_char = c2g;
        var dvw: f64 = d3g;
        var fpl: (B, c_char, f64, B) -> X = fp;
        Xr = fpl(b1w, cvw, dvw, b2w);
        if (cs.strcmp((&tmp[0]) as ptr const c_char, (&out_g[0]) as ptr const c_char) != (0 as c_int)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
