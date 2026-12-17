// source: refs/chibicc/test/decl.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. _Bool variables and casts
// c-note: become SafeC bool with != 0 tests, cast back with as i32.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(1, { var x: c_char = 0 as c_char; sizeof(typeof(x)) as i32 });
    chk(2, { var x: c_short = 0 as c_short; sizeof(typeof(x)) as i32 });
    chk(2, { var x: c_short = 0 as c_short; sizeof(typeof(x)) as i32 });
    chk(4, { var x: i32 = 0; sizeof(typeof(x)) as i32 });
    chk(8, { var x: c_long = 0 as c_long; sizeof(typeof(x)) as i32 });
    chk(8, { var x: c_long = 0 as c_long; sizeof(typeof(x)) as i32 });
    chk(8, { var x: c_longlong = 0 as c_longlong; sizeof(typeof(x)) as i32 });
    chk(0, { var x: bool = false; x as i32 });
    chk(1, { var x: bool = true; x as i32 });
    chk(1, { var x: bool = (2 != 0); x as i32 });
    chk(1, ((1 != 0)) as i32);
    chk(1, ((2 != 0)) as i32);
    chk(0, (((256 as c_char) != (0 as c_char))) as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}