// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr94567.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile on a is dropped; the for-loop over the globals is
// c-note: rewritten with a local mirror of a, (f || c) and
// c-note: (g < (f || c)) are explicit 0/1 i32 values, and every global
// c-note: access is inside unsafe.
var a_g: i32 = 1;
var b_g: i32 = 0;
var c_g: c_short = 0 as c_short;
var d_g: c_short = 4 as c_short;
var f_g: c_short = 2 as c_short;
var g_g: c_short = 0 as c_short;
var e_g: c_ushort = 53736 as c_ushort;
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32, j: i32) -> i32 {
    var r: i32 = i + j;
    if (i != 0 && j != 0) {
        r = 0;
    }
    return r;
}
fn main() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a_g;
    }
    while (av != 0) {
        var kv: c_ushort = 0 as c_ushort;
        var fv: c_short = 0 as c_short;
        var cv: c_short = 0 as c_short;
        var bv: i32 = 0;
        unsafe {
            kv = e_g;
            fv = f_g;
            cv = c_g;
            bv = b_g;
        }
        var gv: c_short = ((kv as i32) >> 3) as c_short;
        unsafe {
            g_g = gv;
        }
        var orv: i32 = 0;
        if (fv != (0 as c_short) || cv != (0 as c_short)) {
            orv = 1;
        }
        var lt: i32 = 0;
        if ((gv as i32) < orv) {
            lt = 1;
        }
        if (foo(lt, bv) != 0) {
            unsafe {
                d_g = 0 as c_short;
            }
        }
        av = 0;
        unsafe {
            a_g = 0;
        }
    }
    var dv: c_short = 0 as c_short;
    unsafe {
        dv = d_g;
    }
    if (dv != (4 as c_short)) {
        abort();
    }
    return 0;
}
