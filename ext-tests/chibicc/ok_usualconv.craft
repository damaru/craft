// source: refs/chibicc/test/usualconv.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Usual arithmetic
// c-note: conversions are spelled with explicit as casts. Negative
// c-note: pointer indexing is inside unsafe. The conditional function
// c-note: pointer call becomes an if expression yielding the function
// c-note: pointer (the known true branch), called through the variable.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct UCT { a: c_char }
fn ret10() -> i32 {
    return 10;
}
fn main() -> i32 {
    chk(0 - 5, (((0 - 10) as c_long) + (5 as c_long)) as i32);
    chk(0 - 15, (((0 - 10) as c_long) - (5 as c_long)) as i32);
    chk(0 - 50, (((0 - 10) as c_long) * (5 as c_long)) as i32);
    chk(0 - 2, (((0 - 10) as c_long) / (5 as c_long)) as i32);
    chk(1, (((0 - 2) as c_long) < ((0 - 1) as c_long)) as i32);
    chk(1, (((0 - 2) as c_long) <= ((0 - 1) as c_long)) as i32);
    chk(0, (((0 - 2) as c_long) > ((0 - 1) as c_long)) as i32);
    chk(0, (((0 - 2) as c_long) >= ((0 - 1) as c_long)) as i32);
    chk(1, ((((0 - 2) as c_long)) < (0 - 1)) as i32);
    chk(1, ((((0 - 2) as c_long)) <= (0 - 1)) as i32);
    chk(0, ((((0 - 2) as c_long)) > (0 - 1)) as i32);
    chk(0, ((((0 - 2) as c_long)) >= (0 - 1)) as i32);
    chk(0, 2147483647 + 2147483647 + 2);
    chk(0 - 1, {
        var x: c_long = 0 as c_long;
        x = (0 - 1) as c_long;
        x as i32
    });
    chk(1, {
        var x: [3]c_char = [0, 1, 2];
        var y: ptr c_char = (&x[1]) as ptr c_char;
        var t: i32 = 0;
        unsafe { t = y[0] as i32; }
        t
    });
    chk(0, {
        var x: [3]c_char = [0, 1, 2];
        var y: ptr c_char = (&x[1]) as ptr c_char;
        var t: i32 = 0;
        unsafe { t = y[0 - 1] as i32; }
        t
    });
    chk(5, {
        var x: UCT = UCT { a: 0 as c_char };
        var y: UCT = UCT { a: 0 as c_char };
        x.a = 5 as c_char;
        y = x;
        y.a as i32
    });
    chk(10, {
        var fp: () -> i32 = if (1 != 0) { ret10 } else { null };
        fp()
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}