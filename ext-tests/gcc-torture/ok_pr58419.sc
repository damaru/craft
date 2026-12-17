// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58419.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: dummy's empty asm volatile("") is dropped (a no-op
// c-note: barrier), as is the noinline attribute. The global
// c-note: short pointer d starts null and is set in main inside
// c-note: unsafe (item-level borrowing of a var global is E401).
// c-note: The foo(*m = ..., ...) arguments and the || are
// c-note: sequenced explicitly, preserving short-circuit: bar()
// c-note: is only called when foo returns 0. foo's char result
// c-note: converts through i32. var globals and pointer derefs
// c-note: are in unsafe.
extern "C" {
    fn abort() -> void;
}
fn dummy() -> void {
}
var a: i32 = 0;
var g: i32 = 0;
var i: i32 = 0;
var k: i32 = 0;
var p: ptr i32 = null;
var b: c_schar = 0;
var e: c_char = 0;
var c: c_short = 0;
var h: c_short = 0;
var d: ptr c_short = null;
fn foo(p1: c_char, p2: i32) -> c_char {
    return ((p1 as i32) - p2) as c_char;
}
fn bar() -> i32 {
    unsafe {
        var q: ptr c_short = (&c) as ptr c_short;
        *q = 1;
        *p = 0;
        return 0;
    }
}
fn main() -> i32 {
    unsafe {
        d = (&c) as ptr c_short;
        b = (-22 as c_schar);
        while ((b as i32) >= -29) {
            var lp: ptr c_short = (&h) as ptr c_short;
            var mp: ptr c_char = (&e) as ptr c_char;
            *lp = a as c_short;
            var dv: i32 = *d as i32;
            var mv: i32 = if ((k != 0) && (dv != 0)) { 1 } else { 0 };
            *mp = mv as c_char;
            var iv: i32 = if (1 > i) { 1 } else { 0 };
            var fv: i32 = (foo(*mp, iv)) as i32;
            var gv: i32 = 0;
            if (fv != 0) {
                gv = 1;
            } else {
                gv = if (bar() != 0) { 1 } else { 0 };
            }
            g = gv;
            b = ((b as i32) - 1) as c_schar;
        }
        dummy();
        return 0;
    }
}
