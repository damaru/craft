// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr117095.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the __int128 branch of j is mapped to c_longlong (no int128 type;
// c-note: j is only tested for zero); char arithmetic is done in i32 and
// c-note: converted back with as; the whole main body is in unsafe because
// c-note: it loops over and dereferences the var globals; the global
// c-note: int *h = &c is built inside that unsafe block.
extern "C" {
    fn abort() -> void;
}
var ga: c_short = 0;
var gb: c_short = 0;
var gc: i32 = 0;
var ge: i32 = 0;
var gz: i32 = 0;
var gf: c_long = 0;
var gg: c_long = 0;
var gh: ptr i32 = null;
var gi: ptr i32 = null;
var gj: c_longlong = 0;
var gk: c_char = 0;
var gl: c_char = 0;
fn foo(n: c_char, o: c_char) -> c_char {
    return ((n as i32) + (o as i32)) as c_char;
}
fn bar(n: c_char, o: c_char) -> c_char {
    if (o == (0 as c_char)) {
        return n;
    }
    return ((n as i32) / (o as i32)) as c_char;
}
fn baz(n: c_short) -> c_short {
    var av: c_short = 0;
    unsafe {
        av = ga;
    }
    return ((n as i32) - (av as i32)) as c_short;
}
fn main() -> i32 {
    unsafe {
        gh = (&gc) as ptr i32;
        var q: ptr c_char = (&gl) as ptr c_char;
        var sp: ptr ptr i32 = (&gi) as ptr ptr i32;
        *sp = (&gz) as ptr i32;
        ge = 0;
        while (ge <= 5) {
            gg = 1 as c_long;
            while (gg <= (5 as c_long)) {
                var ip: ptr i32 = gi;
                var iv: i32 = *ip;
                gk = foo(9 as c_char, iv as c_char);
                var fv: c_long = gf;
                var jv: c_longlong = gj;
                var jbool: i32 = if (jv != (0 as c_longlong)) { 1 } else { 0 };
                var x1: i32 = jbool ^ (gk as i32);
                var narg: c_char = ((fv > (1 as c_long)) as i32) as c_char;
                **sp = (bar(narg, x1 as c_char) as i32);
                gg = gg + (1 as c_long);
            }
            ge += 1;
        }
        var lp: ptr c_char = (&gl) as ptr c_char;
        var qb: bool = q == lp;
        gb = baz((qb as i32) as c_short);
        var hv: ptr i32 = gh;
        *hv = (gb as i32);
        if (gc != 1) {
            abort();
        }
    }
    return 0;
}
