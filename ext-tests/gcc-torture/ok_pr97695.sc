// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97695.c
// tags: portable c89 needs-libc gcc-ext
// c-note: i is renamed i_fn and j is j_fn; i returns ptr i32 (null only)
// c-note: instead of void *. The !h || (g && h == 1) predicate becomes
// c-note: an explicit 0/1 test so g/h is only computed when h != 0.
// c-note: c = &a is built in j inside unsafe, and globals e/b/d are
// c-note: mirrored into locals inside unsafe.
var a_g: ptr i32 = null;
var b_g: i32 = 0;
var c_g: ptr ptr i32 = null;
var d_g: i32 = 0;
var e_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn f_fn(g: i32, h: i32) -> i32 {
    var r: i32 = 0;
    var cond: i32 = 0;
    if (h == 0 || (g != 0 && h == 1)) {
        cond = 1;
    }
    if (cond == 0) {
        r = g / h;
    }
    return r;
}
fn i_fn(g: i32) -> ptr i32 {
    var ev: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        ev = e_g;
        bv = b_g;
    }
    while (ev < 2) {
        if (f_fn(g, 9) == 0) {
            while (bv != 0) {
            }
            return null;
        }
    }
    return null;
}
fn j_fn() -> void {
    var rv: ptr i32 = i_fn(1);
    var dv: i32 = 0;
    unsafe {
        dv = d_g;
    }
    var rv2: ptr i32 = i_fn(dv);
    unsafe {
        c_g = (&a_g) as ptr ptr i32;
        var cp: ptr ptr i32 = c_g;
        *cp = rv2;
    }
}
fn main() -> i32 {
    j_fn();
    return 0;
}
