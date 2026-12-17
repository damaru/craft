// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr91635.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the size guard branch is taken; noipa dropped. Globals
// c-note: b/c/u/v/w/x are renamed gb/gc/gu/gv/gw/gx and the
// c-note: shadowing parameters c/b are renamed cp/bp (SafeC has one
// c-note: namespace). __builtin_add_overflow is rewritten as i64
// c-note: sums with an explicit overflow test against the result
// c-note: type range, truncated assignment to the global, and the
// c-note: overflow flag used as the shift count per C.
extern "C" {
    fn abort() -> void;
}
var gb: c_ushort = 0 as c_ushort;
var gc: c_ushort = 0 as c_ushort;
var gu: i32 = 0;
var gv: i32 = 0;
var gw: i32 = 0;
var gx: i32 = 0;
fn foo(cp: c_ushort) -> i32 {
    var sum: i64 = (0 - (cp as i64)) - 1;
    var ov: i32 = if ((sum < 0) || (sum > 65535)) { 1 } else { 0 };
    unsafe {
        gb = sum as c_ushort;
    }
    var r: c_ushort = (cp << ov) as c_ushort;
    r = (r >> 1) as c_ushort;
    return r as i32;
}
fn bar(bp: c_ushort) -> i32 {
    var r: c_ushort = (bp << ((-14) & 15)) as c_ushort;
    r = (r >> (0 - (~1))) as c_ushort;
    return r as i32;
}
fn baz(e: c_ushort) -> i32 {
    var r: c_ushort = (e << 1) as c_ushort;
    var uv: i32 = 0;
    unsafe {
        uv = gu;
    }
    var sum: i64 = 8719476735;
    sum += uv as i64;
    var ov: i32 = if ((sum < 0) || (sum > 2147483647)) { 1 } else { 0 };
    unsafe {
        gv = sum as i32;
    }
    r = (r >> ov) as c_ushort;
    return r as i32;
}
fn qux(e: c_uint) -> i32 {
    var cv: i32 = 0;
    var wv: i32 = 0;
    var xv: i32 = 0;
    unsafe {
        gc = (~1) as c_ushort;
        gc = (((gc as c_uint) * e)) as c_ushort;
        gc = (gc >> ((-15) & 5)) as c_ushort;
        cv = gc as i32;
        wv = gw;
        xv = gx;
    }
    return cv + wv + xv;
}
fn main() -> i32 {
    if (foo(0xffff as c_ushort) != 0x7fff) {
        abort();
    }
    if (bar(5 as c_ushort) != 5) {
        abort();
    }
    if (baz((0 - 1) as c_ushort) != 0x7fff) {
        abort();
    }
    if (qux(2 as c_uint) != 0x7ffe) {
        abort();
    }
    return 0;
}
