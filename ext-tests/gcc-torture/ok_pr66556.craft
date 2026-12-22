// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr66556.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the anonymous struct with bit-fields f3:15/f5:3 becomes
// c-note: named B_s with plain c_uint fields (all stored values fit
// c-note: their C widths; only semantic reads are used); b/g are
// c-note: renamed gb/gg_s, other globals ga/gc_/gd/ge/gf_ptr/
// c-note: gi_arr/gj/gk_ptr/gl/gh and accessed in unsafe; volatile
// c-note: e and the no-op e[0] read in fn2 are dropped; file-scope
// c-note: pointers &d/&c are built in main; -p1 on c_uint is
// c-note: written (0 as c_uint) - p1.
extern "C" {
    fn abort() -> void;
}
struct B_s { f2: c_uint, f3: c_uint, f5: c_uint, f6: c_short }
var gb: B_s = B_s { f2: (((127 as c_uint) << (16 as c_uint)) | ((128 as c_uint) << (8 as c_uint))), f3: 6 as c_uint, f5: 5 as c_uint, f6: 0 as c_short };
var gg_s: B_s = B_s { f2: 8 as c_uint, f3: 0 as c_uint, f5: 5 as c_uint, f6: 0 as c_short };
var ga: i32 = 0;
var gc_: i32 = 0;
var gd: c_short = 0;
var ge: [237]c_char = [4 as c_char, ..];
var gf_ptr: ptr c_short = null;
var gi_arr: [5]c_short = [3 as c_short, ..];
var gj: c_char = 0;
var gk_ptr: ptr i32 = null;
var gl: c_short = 0;
var gh: i32 = 8;
fn fn1_fn(p1: c_uint) -> c_uint {
    return (0 as c_uint) - p1;
}
fn fn2_fn(p1: c_char) -> void {
    unsafe {
        ga = p1 as i32;
    }
}
fn fn3_fn() -> c_short {
    var rv: c_short = 0;
    unsafe {
        var kp: ptr i32 = gk_ptr;
        *kp = 4;
        var fp: ptr c_short = gf_ptr;
        rv = *fp;
    }
    return rv;
}
fn main() -> i32 {
    unsafe {
        gf_ptr = (&gd) as ptr c_short;
        gk_ptr = (&gc_) as ptr i32;
        var nptr: ptr c_short = (&gi_arr[4]) as ptr c_short;
        var bf5: i32 = gb.f5 as i32;
        var gf3: c_uint = gg_s.f3;
        var bf2: c_uint = gb.f2;
        var hv: i32 = gh;
        var jv: i32 = gj as i32;
        var boolv: i32 = 0;
        if (hv != 0) {
            if (jv != 0) {
                boolv = 1;
            }
        }
        var cmpv: c_uint = if (boolv <= bf5) { (1 as c_uint) } else { (0 as c_uint) };
        var m: c_uint = fn1_fn(cmpv);
        gl = if ((m > gf3)) { (1 as c_short) } else { (0 as c_short) };
        *nptr = 3 as c_short;
        fn2_fn((((bf2 >> (15 as c_uint)) as i32)) as c_char);
        if (((ga & 255) != 255)) {
            abort();
        }
    }
    return 0;
}
