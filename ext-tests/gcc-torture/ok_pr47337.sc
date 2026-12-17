// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr47337.c
// tags: portable c99 needs-libc gcc-ext
// c-note: f is a var global pointer set inside unsafe (item-level
// c-note: borrowing of var global d is E401); w is a var global
// c-note: pointer to a const c_char array, set in main; the baz
// c-note: goto lab stays inside unsafe; __builtin_strcmp becomes
// c-note: cinclude strcmp; array indexes from c_uint are cast to
// c-note: usize; short results are cast explicitly.
use cs = cinclude("string.h");
var a: [256]c_uint = [0, ..];
var b: c_uint = 0;
var c: c_char = 0;
var d: i32 = 0;
var f: ptr i32 = null;
var e: c_longlong = 0;
var w: ptr c_char = null;
const w_str: [2]c_char = ['2' as c_char, 0];
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_longlong, y: c_longlong) -> c_short {
    return ((x / y) as c_short);
}
fn bar(x: c_char, y: c_char) -> c_char {
    return (((x as i32) - (y as i32)) as c_char);
}
fn baz(x: i32, y: i32) -> i32 {
    unsafe {
        f = (&d) as ptr i32;
        *f = ((y != ((y * 3) as c_short as i32)) as i32);
        for (c = 0; (c as i32) < 2; c = ((c as i32) + 1) as c_char) {
        lab:
            if (d != 0) {
                if (e != 0) {
                    e = 1;
                } else {
                    return x;
                }
            } else {
                d = 1;
                goto lab;
            }
            f = (&d) as ptr i32;
        }
    }
    return x;
}
fn fnx(x: c_ulonglong, y: i32) -> void {
    if (y == 0) {
        unsafe {
            b = a[((b & 1 as c_uint) as usize)];
            b = a[((b & 1 as c_uint) as usize)];
            b = a[(((b ^ ((x & 1 as c_ulonglong) as c_uint)) & 1 as c_uint) as usize)];
            b = a[(((b ^ ((x & 1 as c_ulonglong) as c_uint)) & 1 as c_uint) as usize)];
        }
    }
}
fn main() -> i32 {
    var h: i32 = 0;
    var k: c_uint = 0;
    var l: [8]i32 = [0, ..];
    var one_str: [2]c_char = ['1' as c_char, 0];
    unsafe {
        w = (&w_str[0]) as ptr c_char;
        if (cs.strcmp(w as ptr const c_char, (&one_str[0]) as ptr const c_char) == 0) {
            h = 1;
        }
    }
    for (var i: i32 = 0; i < 256; i += 1) {
        for (var j: i32 = 8; j > 0; j -= 1) {
            k = 1;
        }
        unsafe {
            a[i] = k;
        }
    }
    for (var i2: i32 = 0; i2 < 8; i2 += 1) {
        l[i2] = 0;
    }
    var dv: i32 = 0;
    unsafe {
        d = bar(c, c) as i32;
        dv = baz(c as i32, 1 | (foo((l[0] as c_longlong), 10) as i32));
        d = dv;
        fnx(dv as c_ulonglong, h);
        fnx(e as c_ulonglong, h);
        if (d != 0) {
            abort();
        }
    }
    return 0;
}
