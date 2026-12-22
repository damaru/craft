// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr112581-1.c
// tags: portable c89
// c-note: uninitialized h/i become zero locals (h is only read through
// c-note: b||h with b nonzero, preserving the result); the large int b is
// c-note: built from a u64 local cast to i32 in unsafe; globals are mirrored
// c-note: in locals with writes back inside unsafe; the L/goto loop restart
// c-note: is kept as a labeled unsafe goto inside the loop body.
var ga: i32 = 0 - 1;
var gb: i32 = 0;
var gc: i32 = 0;
var gd: i32 = 0;
var ge: i32 = 0;
var gf: i32 = 3;
var gg: i32 = 0;
fn main() -> i32 {
    var lh: c_uint = 0;
    var li: i32 = 0;
    unsafe {
        var bv64: u64 = 2501896061;
        gb = bv64 as i32;
    }
    for (var iter: i32 = 0; iter < 1; iter += 1) {
        var la: i32 = 0;
        var lb: i32 = 0;
        var lc: i32 = 0;
        var lf: i32 = 0;
        var le: i32 = 0;
        unsafe {
            la = ga;
            lb = gb;
            lc = gc;
            lf = gf;
            le = ge;
        }
        var x1: c_ulong = (6 as c_ulong) ^ (la as c_ulong);
        var q1: c_ulong = x1 / (lb as c_ulong);
        var neg1: c_ulong = (0 as c_ulong) - q1;
        var comp1: c_ulong = ~neg1;
        var lj: i32 = comp1 as i32;
lab:
        if ((lb != 0) && (lf == 0)) {
            continue;
        }
        if (lc != 0) {
            li = 1;
        }
        if (lj != 0) {
            li = 0;
            while (le != 0) {
            }
        }
        var lg: i32 = (0 - 1) % lb;
        var tb: c_uint = if ((lb != 0) || (lh != 0)) { 1 as c_uint } else { 0 as c_uint };
        lh = ~tb;
        var nf: i32 = if (lg != 0) { 1 } else { 0 };
        var na: i32 = if (la != 0) { 1 } else { 0 };
        unsafe {
            gg = lg;
            gf = nf;
            ga = na;
        }
        lf = nf;
        la = na;
        if (na == 0) {
            lh = 0 as c_uint;
        }
        var hv: u64 = 4294967294;
        var hlim: c_uint = hv as c_uint;
        while (lh > hlim) {
            if (li != 0) {
                break;
            }
        }
        if (lc != 0) {
            unsafe {
                goto lab;
            }
        }
        unsafe {
            gd = iter + 1;
        }
    }
    return 0;
}
