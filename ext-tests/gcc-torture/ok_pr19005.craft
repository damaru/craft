// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr19005.c
// tags: portable c89 needs-libc
// c-note: file-scope vars v/s are read and written only inside unsafe;
// c-note: the main loop counter is a local mirrored into v each round
// c-note: (bar reads the global v). unsigned char is c_uchar, compared
// c-note: after widening to i32.
extern "C" {
    fn abort() -> void;
}
var v: i32 = 0;
var s: i32 = 0;
fn bar(av: i32, bv: i32) -> void {
    var x: c_uchar = 0;
    var sv: i32 = 0;
    unsafe {
        x = v as c_uchar;
        sv = s;
    }
    var xp1: i32 = ((x as i32) + 1) as c_uchar as i32;
    if (sv == 0) {
        if (av != (x as i32) || bv != xp1) { abort(); }
    } else if (av != xp1 || bv != (x as i32)) {
        abort();
    }
    unsafe { s = s ^ 1; }
}
fn foo(x: i32) -> i32 {
    var av: c_uchar = x as c_uchar;
    var bv: c_uchar = (x + 1) as c_uchar;
    bar(av as i32, bv as i32);
    av = av ^ bv;
    bv = bv ^ av;
    av = av ^ bv;
    bar(av as i32, bv as i32);
    return 0;
}
fn main() -> i32 {
    var vv: i32 = -10;
    while (vv < 266) {
        unsafe { v = vv; }
        foo(vv);
        vv += 1;
    }
    return 0;
}
