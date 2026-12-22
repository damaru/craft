// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr83383.c
// tags: portable c89 needs-libc
// c-note: constants above i32 max are composed from 16-bit chunks
// c-note: (E313); ternaries become if/else temporaries; globals are in
// c-note: unsafe.
var a: c_ulonglong = 16 as c_ulonglong;
var b: c_uchar = 195 as c_uchar;
var c: c_ulonglong = (0 as c_ulonglong) - (1 as c_ulonglong);
var d: c_uchar = 1 as c_uchar;
var e: [2]c_ulonglong = [((((12880 as c_ulonglong) * (65536 as c_ulonglong) + (11197 as c_ulonglong)) * (65536 as c_ulonglong) + (26197 as c_ulonglong)) * (65536 as c_ulonglong) + (43302 as c_ulonglong)), 0 as c_ulonglong];
var f: [2]c_ulonglong = [0 as c_ulonglong, ((((31921 as c_ulonglong) * (65536 as c_ulonglong) + (17383 as c_ulonglong)) * (65536 as c_ulonglong) + (40953 as c_ulonglong)) * (65536 as c_ulonglong) + (42311 as c_ulonglong))];
var g: c_ulonglong = ((((17949 as c_ulonglong) * (65536 as c_ulonglong) + (50356 as c_ulonglong)) * (65536 as c_ulonglong) + (19440 as c_ulonglong)) * (65536 as c_ulonglong) + (63168 as c_ulonglong));
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
    unsafe {
        var av: i32 = (a as c_schar) as i32;
        a = (((av < (b as i32)) as i32) as c_ulonglong);
        var t1: c_ulonglong = 0 as c_ulonglong;
        if (d != 0 as c_uchar) {
            t1 = e[0];
        }
        var prod: c_ulonglong = f[1] * a;
        var t2: c_ulonglong = 0 as c_ulonglong;
        if (prod != 0 as c_ulonglong) {
            t2 = 1 as c_ulonglong;
        } else {
            t2 = g;
        }
        c = t1 - t2;
    }
}
fn main() -> i32 {
    var expv: c_ulonglong = ((((12880 as c_ulonglong) * (65536 as c_ulonglong) + (11197 as c_ulonglong)) * (65536 as c_ulonglong) + (26197 as c_ulonglong)) * (65536 as c_ulonglong) + (43301 as c_ulonglong));
    unsafe {
        foo();
        if (a != 1 as c_ulonglong || c != expv) {
            abort();
        }
    }
    return 0;
}
