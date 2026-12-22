// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr48381.c
// tags: portable c89
// c-note: the extern function named fn is renamed fn_ext (keyword).
// c-note: signed alone is i32; char is c_char. The shift count is
// c-note: converted to i32 (TI-55). Argument evaluation order is
// c-note: unspecified in C and sequenced by hand; the read of the
// c-note: var global t.s is inside unsafe.
struct S {
    s: i32
}
var t: S = S { s: 0 };
extern "C" {
    fn baz() -> i32;
    fn fn_ext(a: i32, b: c_uint, c: i32, d: c_uint, e: c_char) -> void;
}
fn foo(x: i32, y: c_uint) -> c_char {
    if ((x < 0) || (y >= (32 as c_uint))) {
        return 1 as c_char;
    }
    var ys: i32 = y as i32;
    var sh: i32 = x >> ys;
    return sh as c_char;
}
fn bar(x: c_longlong, y: c_long) -> c_longlong {
    if (y < (0 as c_long)) {
        return 1 as c_longlong;
    } else {
        return x - (y as c_longlong);
    }
}
fn tst(x: i32, y: c_uint, z: c_uint, w: c_char) -> void {
    var v: [2]c_uint = [0, ..];
    var ts: i32 = 0;
    unsafe {
        ts = t.s;
    }
    var a1: i32 = if ((w != (0 as c_char)) || (baz() != 0)) { 1 } else { 0 };
    var bres: c_longlong = bar(z as c_longlong, w as c_long);
    var cmp1: bool = bres <= (v[0] as c_longlong);
    var cmp1i: i32 = cmp1 as i32;
    var fr: c_char = foo(cmp1i, x as c_uint);
    fn_ext(a1, y, ts, y, fr);
}
