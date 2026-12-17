// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr89235.c
// tags: portable c89 gcc-ext
// c-note: the #pragma omp declare simd lines are dropped (no SafeC
// c-note: equivalent; the functions keep their plain meaning). !!fl is
// c-note: spelled fl != 0, and the chained assignment in gg is sequenced
// c-note: through locals. Global accesses are in unsafe.
var a1: i32 = 0;
var dr: i32 = 0;
var xm: i32 = 0;
var ly: i32 = 0;
var zb: i32 = 0;
var g9: i32 = 0;
var il: i32 = 0;
var wt: c_long = 0;
var mq: c_uint = 0;
var br: i32 = 0;
var e7: i32 = 0;
var rm: i32 = 0;
var t4: i32 = 0;
var jb: i32 = 0;
var ry: i32 = 0;
extern "C" {
    fn fi() -> i32;
}
fn z5(fl: i32) -> i32 {
    unsafe {
        while (br < 1) {
            while (e7 != 0) {
                while (mq != (1 as c_uint)) {
                    if (fl != 0) {
                        wt = rm as c_long;
                        fi();
                    }
                    mq += (1 as c_uint);
                }
            }
        }
    }
    return 0;
}
fn gg() -> void {
    unsafe {
        var rv: i32 = rm;
        var zr: i32 = z5(rv);
        t4 = rv;
        rm = zr;
        jb = z5(rm);
        ry = fi();
    }
}
fn hl() -> void {
    while (true) {
        gg();
        gg();
        gg();
    }
}
fn cw() -> i32 {
    return 0;
}
