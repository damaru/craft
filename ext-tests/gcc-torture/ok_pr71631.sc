// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr71631.c
// tags: portable c89 needs-libc
// c-note: volatile on v/d/e is dropped; *s++ is sequenced as
// c-note: read, increment, then the body read; the "AB" literal
// c-note: becomes a local c_char array so it can be passed as
// c-note: ptr const c_char; the string parameter is declared var
// c-note: because the C body increments it.
extern "C" {
    fn abort() -> void;
}
var v: c_char = 0;
var a: i32 = 1;
var b: i32 = 1;
var c: i32 = 1;
fn foo(var s: ptr const c_char) -> void {
    unsafe {
        while (true) {
            var ch: c_char = *s;
            s = s + 1;
            if (ch == 0) {
                break;
            }
            v = *s;
        }
    }
}
fn main() -> i32 {
    unsafe {
        var d: i32 = 1;
        var e: i32 = 1;
        var f: i32 = 1 / a;
        var g: i32 = if (((1 as c_uint)) < ((f as c_uint))) { 1 } else { 0 };
        var h: i32 = 2 + g;
        var i1: i32 = 3 % h;
        var j: i32 = if (e != 0 && b != 0) { 1 } else { 0 };
        var k1: i32 = if (1 == c) { 1 } else { 0 };
        var l: i32 = if (d != 0) { 1 } else { 0 };
        var m: c_short = (((0 - 1) * i1 * l) as c_short);
        var x: c_short = ((j * (k1 * (m as i32))) as c_short);
        if (i1 == 1) {
            var lit: [3]c_char = [('A' as c_char), ('B' as c_char), 0];
            foo((&lit[0]) as ptr const c_char);
        }
        if (((x as i32)) != (0 - 1)) {
            abort();
        }
        return 0;
    }
}
