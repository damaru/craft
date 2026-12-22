// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57861.c
// tags: portable c89 needs-libc
// c-note: the global pointer g starts null and is set in main
// c-note: inside unsafe (item-level borrowing of a var global is
// c-note: E401). Boolean results assigned to int/short fields go
// c-note: through if expressions. var globals and pointer derefs
// c-note: are in unsafe.
extern "C" {
    fn abort() -> void;
}
var a: c_short = 1;
var f: c_short = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var g: ptr i32 = null;
var h: i32 = 0;
var i: i32 = 0;
var j: i32 = 0;
var e: c_uint = 0;
fn foo(p: c_char) -> i32 {
    unsafe {
        var k: i32 = 0;
        while (c < 2) {
            var pv: i32 = p as i32;
            j = 0;
            var iv: i32 = if (pv != 0) { 1 } else { 0 };
            i = iv;
            k = i * pv;
            if (e < (k as c_uint)) {
                var fp: ptr c_short = (&f) as ptr c_short;
                a = if ((d != 0) && (h != 0)) { (1 as c_short) } else { (0 as c_short) };
                *fp = 0;
            }
            c += 1;
        }
        return 0;
    }
}
fn main() -> i32 {
    unsafe {
        g = (&b) as ptr i32;
        *g = foo((a as i32) as c_char);
        if (a != (0 as c_short)) {
            abort();
        }
        return 0;
    }
}
