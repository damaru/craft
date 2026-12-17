// source: refs/chibicc/test/offsetof.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. offsetof has no SafeC
// c-note: form, so each offset is the usize address difference between
// c-note: the field and the object inside unsafe (TI-10).
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct OffT { a: i32, b: c_char, c: i32, d: f64 }
fn main() -> i32 {
    chk(0, {
        var x: OffT = OffT { a: 0, b: 0 as c_char, c: 0, d: 0.0 };
        var d: i32 = 0;
        unsafe { d = (((&x.a) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i32; }
        d
    });
    chk(4, {
        var x: OffT = OffT { a: 0, b: 0 as c_char, c: 0, d: 0.0 };
        var d: i32 = 0;
        unsafe { d = (((&x.b) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i32; }
        d
    });
    chk(8, {
        var x: OffT = OffT { a: 0, b: 0 as c_char, c: 0, d: 0.0 };
        var d: i32 = 0;
        unsafe { d = (((&x.c) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i32; }
        d
    });
    chk(16, {
        var x: OffT = OffT { a: 0, b: 0 as c_char, c: 0, d: 0.0 };
        var d: i32 = 0;
        unsafe { d = (((&x.d) as ptr c_char) as usize - ((&x) as ptr c_char) as usize) as i32; }
        d
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}