// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr104814.c
// tags: portable c89 needs-libc
// c-note: the global pointer e is built in main in unsafe
// c-note: (item-level borrowing of a var global is E401); the
// c-note: globals become var globals accessed in unsafe. The
// c-note: ++/-- updates on globals are sequenced explicitly.
var a_g: c_short = 0 as c_short;
var b_g: c_long = 0 as c_long;
var c_g: i32 = 7;
var d_g: c_char = 0 as c_char;
var e_ptr: ptr c_short = null;
var f_g: c_long = 0 as c_long;
extern "C" {
    fn abort() -> void;
}
fn foo_fn(h: c_ulong, j: c_long) -> c_ulong {
    if (j == (0 as c_long)) {
        return h;
    }
    return h / (j as c_ulong);
}
fn main() -> i32 {
    unsafe {
        e_ptr = (&a_g) as ptr c_short;
    }
    var k: c_long = 0 as c_long;
    unsafe {
        k = f_g;
    }
    while (true) {
        var cv: i32 = 0;
        unsafe {
            cv = c_g;
        }
        if (cv == 0) {
            break;
        }
        for (var i: i32 = 0; i < 7; i += 1) {
        }
        var bv: c_long = 0 as c_long;
        var fv: c_long = 0 as c_long;
        unsafe {
            b_g = b_g - 1;
            bv = b_g;
            fv = f_g;
        }
        var m: c_ulong = foo_fn(fv as c_ulong, bv);
        var ev: c_short = 0 as c_short;
        unsafe {
            ev = *e_ptr;
        }
        var dv: i32 = ((m as c_char) as i32) | (ev as i32);
        var res: c_char = ((dv <= 43165) as i32) as c_char;
        unsafe {
            d_g = res;
            c_g = c_g - 1;
        }
    }
    var bv2: c_long = 0 as c_long;
    unsafe {
        bv2 = b_g;
    }
    if (bv2 != (0 as c_long) - 7) {
        abort();
    }
    return 0;
}
