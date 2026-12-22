// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030626-1.c
// tags: portable c89 needs-libc
// c-note: C extern sprintf becomes cinclude stdio; string literal with
// c-note: embedded NUL becomes an explicit c_char array; global buf write is
// c-note: inside unsafe; c_int result converted to i32.
use io = cinclude("stdio.h");
var buf: [10]c_char = [0, ..];
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var fmt: [8]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char];
    var l: i32 = 0;
    unsafe {
        l = io.sprintf((&buf[0]) as ptr c_char, (&fmt[0]) as ptr const c_char) as i32;
    }
    if (l != 3) {
        abort();
    }
    return 0;
}
