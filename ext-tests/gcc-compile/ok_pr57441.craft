// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr57441.c
// tags: portable c89
// c-note: the func_65 prototype is dropped and func_65 is
// c-note: defined before func_1 (forward declarations are not
// c-note: accepted). baz's use of a and func_65's accesses to the
// c-note: globals and *e are inside unsafe. The b-- in the baz
// c-note: call is sequenced (old value passed, then decrement);
// c-note: baz reads only a, so the order is unobservable.
var a: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: ptr i32 = null;
var b: c_uchar = 0;
fn baz(p1: c_char) -> c_char {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    return ((p1 as i32) * av) as c_char;
}
fn func_65() -> void {
    var oldb: c_uchar = 0;
    unsafe {
        oldb = b;
        b = (b - (1 as c_uchar));
    }
    var r: c_char = baz(oldb as c_char);
    unsafe {
        d = r as i32;
    }
    var ev: i32 = 0;
    unsafe {
        ev = *e;
    }
    if (ev != 0) {
        unsafe {
            b = (b - (1 as c_uchar));
        }
    }
    unsafe {
        c = 0;
    }
}
fn func_1() -> void {
    func_65();
    func_65();
}
