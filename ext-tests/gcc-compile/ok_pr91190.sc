// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr91190.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_printf becomes printf from cinclude
// c-note: stdio.h. The GNU ?: omitted middle operand is
// c-note: expanded. Large index constants and the large
// c-note: multiplier are composed from smaller literals
// c-note: (literals above i32 max are rejected, E313), and
// c-note: index types convert to usize. Global accesses are
// c-note: sequenced inside unsafe blocks.
use io = cinclude("stdio.h");
var a: [1]c_uint = [0 as c_uint];
var c: c_uint = 0 as c_uint;
var d: c_long = 0 as c_long;
var h: c_long = 0 as c_long;
var e: [2]i32 = [0, 0];
var f: i32 = 0;
var g: i32 = 0;
var i: c_char = 0 as c_char;
fn main() -> i32 {
    var k: c_char = 0 as c_char;
    var l: i32 = 0;
    while (true) {
        var cond: bool = false;
        unsafe {
            cond = (i != (0 as c_char)) || (d != (0 as c_long));
        }
        if (!cond) {
            break;
        }
        var gv: i32 = 0;
        unsafe {
            gv = g;
        }
        if (gv != 0) {
            while (true) {
            }
        }
        unsafe {
            e[1] = 0;
        }
        var m: [2]c_long = [0 as c_long, 0 as c_long];
        var hv: c_long = 0 as c_long;
        unsafe {
            hv = h;
        }
        var big: c_long = ((22374 as c_long) * (100000 as c_long)) + (20170 as c_long);
        var n: c_long = ~((3 as c_long) & ((5 as c_long) | ((hv | (9 as c_long)) * big)));
        unsafe {
            g = ((90 as c_long) * n) as i32;
        }
        var idx1: usize = (300000 as usize) * (1000 as usize);
        var bv: c_char = m[idx1] as c_char;
        var j: c_char = 0 as c_char;
        unsafe {
            var idxu: c_uint = c ^ ((bv as c_uint) & (5 as c_uint));
            c = (5 as c_uint) ^ a[idxu as usize];
        }
        var o: i32 = 0;
        unsafe {
            o = d as i32;
        }
        if (o != 0) {
            k = o as c_char;
        } else {
            k = j;
        }
        if (k != (0 as c_char)) {
            l = 0;
            while (l < 3) {
                var t1: u64 = 200000 as u64;
                t1 = t1 * (1000000000 as u64);
                t1 = t1 * (1000 as u64);
                var idx2: usize = t1 as usize;
                if (m[idx2] != (0 as c_long)) {
                    var fv: i32 = 0;
                    unsafe {
                        fv = f;
                    }
                    io.printf("%d", fv);
                }
                l += 1;
            }
        }
    }
    return 0;
}
