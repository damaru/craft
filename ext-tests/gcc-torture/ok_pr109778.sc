// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr109778.c
// tags: portable c89 needs-libc
// c-note: the global pointer e is built in main in unsafe
// c-note: (item-level borrowing of a var global is E401); the
// c-note: globals become var globals accessed in unsafe. The
// c-note: uchar arithmetic in foo is computed in i32 and cast
// c-note: back to c_uchar at each assignment (C promotion plus
// c-note: truncation). The missing return in main is added.
var a_g: i32 = 0;
var b_g: i32 = 0;
var c_g: i32 = 0;
var d_g: i32 = 0;
var e_ptr: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(var x: c_uchar) -> c_uchar {
    var t1: i32 = (x as i32) << 1;
    x = (1 | t1) as c_uchar;
    var xv: i32 = x as i32;
    var t2: i32 = (xv >> 4) | (xv << 4);
    x = t2 as c_uchar;
    return x;
}
fn bar_fn(x: c_uint) -> void {
    var arg: c_uchar = ((x + (86 as c_uint))) as c_uchar;
    var fv: i32 = foo_fn(arg) as i32;
    var res: i32 = (8 > fv - 86) as i32;
    unsafe {
        var ep: ptr i32 = e_ptr;
        *ep = res;
    }
}
fn main() -> i32 {
    unsafe {
        e_ptr = (&c_g) as ptr i32;
    }
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = a_g;
        bv = b_g;
    }
    var dv: i32 = ((av != 0) && (bv != 0)) as i32;
    unsafe {
        d_g = dv;
    }
    bar_fn((dv + 4) as c_uint);
    var cv: i32 = 0;
    unsafe {
        cv = c_g;
    }
    if (cv != 1) {
        abort();
    }
    return 0;
}
