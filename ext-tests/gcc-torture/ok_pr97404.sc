// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97404.c
// tags: portable c89 needs-libc gcc-ext
// c-note: definitions are ordered h, j, l, m, main (no forward
// c-note: declarations) and the bodiless l declaration is dropped.
// c-note: the f = &c global is built inside m in unsafe (no item-level
// c-note: borrowing of a var global) and written through a local copy.
var a_g: c_char = 0 as c_char;
var b_g: c_char = 0 as c_char;
var c_g: c_long = 0 as c_long;
var d_g: c_short = 0 as c_short;
var e_g: c_short = 0 as c_short;
var f_g: ptr c_long = null;
var g_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn h_fn(i: c_schar) -> c_char {
    return 0 as c_char;
}
fn j_fn(i: c_short, k: i32) -> c_short {
    var r: c_short = 0 as c_short;
    if (i >= (0 as c_short)) {
        r = ((i as i32) >> k) as c_short;
    }
    return r;
}
fn l_fn() -> void {
    var gv: i32 = 0;
    unsafe {
        gv = g_g;
    }
    var av: c_char = ((5 as i32) | gv) as c_char;
    unsafe {
        a_g = av;
    }
    var bv: c_char = h_fn(av as c_schar);
    unsafe {
        b_g = bv;
    }
}
fn m_fn() -> void {
    var dv: c_short = 0 as c_short;
    unsafe {
        dv = d_g;
    }
    var ev: c_short = j_fn(((dv as i32) | 9766) as c_short, 11);
    unsafe {
        e_g = ev;
    }
    unsafe {
        f_g = (&c_g) as ptr c_long;
        var fp: ptr c_long = f_g;
        *fp = ev as c_long;
    }
}
fn main() -> i32 {
    m_fn();
    var cv: c_long = 0 as c_long;
    unsafe {
        cv = c_g;
    }
    if (cv != (4 as c_long)) {
        abort();
    }
    return 0;
}
