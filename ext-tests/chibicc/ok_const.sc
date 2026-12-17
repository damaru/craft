// source: refs/chibicc/test/const.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. The bare qualifier-only
// c-note: declarations become zero-initialized dummy variables. Pointer
// c-note: casts and dereferences are inside unsafe.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    {
        var x1: i32 = 0;
    }
    {
        var x2: i32 = 0;
    }
    {
        var x3: i32 = 0;
    }
    {
        var x4: i32 = 0;
    }
    chk(5, { const x: i32 = 5; x });
    chk(8, {
        const x: i32 = 8;
        var y: ptr i32 = (&x) as ptr i32;
        var t: i32 = 0;
        unsafe { t = *y; }
        t
    });
    chk(6, {
        const x: i32 = 6;
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = (&x) as ptr i32;
            t = *p;
        }
        t
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}