// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr71272.c
// tags: portable c89 needs-cpp
// c-note: The hex constant 0xE7BC92A3EDA01CD8 exceeds i32 literal range
// c-note: (E313), so it is composed from 16-bit chunks in c_ulonglong. (d =
// c-note: p2) is sequenced first, then the unsigned comparison against it,
// c-note: then the false (0, 0) operand of || is dropped with no side
// c-note: effect. -2L is spelled as a plain i32 local.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn f1(p1: i32, p2: i32) -> i32 {
    return p1 - p2;
}
fn f2(p1: c_short, var p2: c_short) -> void {
    while (true) {
        var xv: i32 = 1 ^ (p2 as i32);
        if (5 < xv) {
            while (true) {
                var av: i32 = 0;
                unsafe {
                    av = a;
                }
                if (av == 0) {
                    break;
                }
                while (true) {
                    var p2v: i32 = p2 as i32;
                    var big: c_ulonglong = ((((0xE7BC as c_ulonglong) << 48) | ((0x92A3 as c_ulonglong) << 32)) | ((0xEDA0 as c_ulonglong) << 16)) | (0x1CD8 as c_ulonglong);
                    var res: bool = false;
                    unsafe {
                        d = p2v;
                    }
                    res = big < (p2v as c_ulonglong);
                    unsafe {
                        b = res as i32;
                    }
                    break;
                }
            }
        }
        if (p1 != (0 as c_short)) {
            break;
        }
        p2 = 5 as c_short;
    }
}
fn f3(x: i32) -> void {
    var tmp: i32 = -2;
    var xv2: i32 = (x != 10) as i32;
    var r: i32 = f1(90, xv2);
    var cv: i32 = 0;
    unsafe {
        c = r;
        cv = c;
    }
    f2(cv as c_short, tmp as c_short);
}
