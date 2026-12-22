// source: refs/chibicc/test/typeof.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. typeof(int) becomes i32
// c-note: and typeof("foo") becomes the [4]c_char array type of the
// c-note: string literal; the anonymous struct becomes a named struct.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct TyABC3 { a: i32, b: i32, c: i32 }
fn main() -> i32 {
    chk(3, { var x: i32 = 3; x });
    chk(3, { var x: typeof(1) = 3; x });
    chk(4, {
        var x: i32 = 0;
        var y: typeof(x) = 0;
        sizeof(typeof(y)) as i32
    });
    chk(8, {
        var x: i32 = 0;
        var p: ptr i32 = (&x) as ptr i32;
        var y: typeof(p) = p;
        sizeof(typeof(y)) as i32
    });
    chk(4, {
        var x: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
        sizeof(typeof(x)) as i32
    });
    chk(12, sizeof(TyABC3) as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}