// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53495.c
// tags: portable c89
// c-note: definitions are ordered fn1, fn3, fn2, fn4 (forward
// c-note: prototypes are rejected); the || chain in fn1 is
// c-note: sequenced so the 1 >> p2 shift is only reached at p2 == 0.
// c-note: -1L becomes (0 - 1) in the xor; globals are in unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var g: i32 = 0;
fn fn1(p1: c_char, p2: i32) -> c_char {
    if (p1 != (0 as c_char)) {
        return p1;
    }
    if (p2 < 0) {
        return p1;
    }
    if (p2 >= 1) {
        return p1;
    }
    var sh: i32 = 1 >> p2;
    if (sh != 0) {
        return p1;
    }
    return 0 as c_char;
}
fn fn3() -> i32 {
    unsafe {
        b = 3;
        while (b != 0) {
            b -= 1;
            c += 1;
        }
        g = if (0 >= c) { 1 } else { 0 };
    }
    return 0;
}
fn fn2(p1: ptr i32, p2: i32) -> c_longlong {
    var f: i32 = 0 - 1;
    unsafe {
        while (c <= 1) {
            *p1 = 0;
            *p1 = fn1((c as c_char), p2 ^ f) as i32;
            c += 1;
        }
        a = 0;
        e = p2;
    }
    return 0 as c_longlong;
}
fn fn4() -> void {
    var t: i32 = fn3();
    var dv: i32 = 0;
    unsafe {
        dv = d;
    }
    var bp: ptr i32 = null;
    unsafe {
        bp = (&a) as ptr i32;
    }
    var r: c_longlong = fn2(bp, dv);
}
