// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr68328.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; the empty
// c-note: asm volatile memory barriers in foo/bar are dropped (they
// c-note: have no observable effect here); uninitialised locals are
// c-note: zero-initialised; signed/unsigned char casts are explicit.
extern "C" {
    fn abort() -> void;
}
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 1;
var d: i32 = 1;
var e: i32 = 0;
fn foo() -> i32 {
    return 4195552;
}
fn bar(x: i32, y: i32) -> void {
    if (y == 0) {
        abort();
    }
}
fn baz(x: i32) -> i32 {
    unsafe {
        var g: c_char = 0;
        var h: c_char = 0;
        var i1: i32 = 0;
        var j: i32 = 0;
        foo();
        while (true) {
            if (c != 0) {
                h = d as c_char;
            }
            g = if ((h as i32) < x) { h } else { (0 as c_char) };
            var gv: i32 = (g as i32) - 120;
            var uv: c_uchar = gv as c_uchar;
            var xv: c_uchar = uv ^ (1 as c_uchar);
            var sc: c_schar = xv as c_schar;
            i1 = sc as i32;
            j = if (i1 > 97) { 1 } else { 0 };
            if ((a - j) != 0) {
                bar(0x123456, 0);
            }
            if (b == 0) {
                return e;
            }
        }
    }
}
fn main() -> i32 {
    baz(2);
    return 0;
}
