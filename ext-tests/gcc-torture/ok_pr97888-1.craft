// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97888-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_unreachable after the g test is dropped (g is
// c-note: f % 1, always 0, so abort is unreachable there too and the
// c-note: check is kept). (~0 && a) is an explicit 0/1 value. The
// c-note: h > -173 branch (which would divide by i == 0) is never
// c-note: taken because h stays -173. Global accesses are in unsafe.
var a_g: i32 = 1;
var c_g: i32 = 4;
var d_g: i32 = 0;
var e_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var fv: i32 = 0 - 173;
    for (var bv: i32 = 0; bv < 10; bv += 1) {
        var av: i32 = 0;
        var cv: i32 = 0;
        var dv: i32 = 0;
        unsafe {
            av = a_g;
            cv = c_g;
            dv = d_g;
        }
        var t: i32 = 0 - 1;
        var cond: i32 = 0;
        if (t != 0 && av != 0) {
            cond = 1;
        }
        var gv: i32 = fv % cond;
        if (gv != 0) {
            abort();
        }
        var hv: i32 = 0;
        var iv: i32 = 0;
        if (cv != 0) {
            hv = fv;
        }
        if (hv > (0 - 173)) {
            unsafe {
                e_g = dv / iv;
            }
        }
        fv = hv;
    }
    if (fv != (0 - 173)) {
        abort();
    }
    return 0;
}
