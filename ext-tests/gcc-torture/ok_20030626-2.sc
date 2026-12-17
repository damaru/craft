// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030626-2.c
// tags: portable c89 needs-libc
// c-note: C extern sprintf becomes cinclude stdio; format/string literals
// c-note: become c_char arrays; i++ in the ternary is sequenced as old = i;
// c-note: i += 1 with if/else selecting the string; sizeof("other string")
// c-note: - 1 is the constant 12; global buf write is inside unsafe.
use io = cinclude("stdio.h");
var buf: [40]c_char = [0, ..];
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var i: i32 = 0;
    var old: i32 = i;
    i += 1;
    const fmt: [3]c_char = ['%' as c_char, 's' as c_char, 0 as c_char];
    const s_other: [13]c_char = ['o' as c_char, 't' as c_char, 'h' as c_char, 'e' as c_char, 'r' as c_char, ' ' as c_char, 's' as c_char, 't' as c_char, 'r' as c_char, 'i' as c_char, 'n' as c_char, 'g' as c_char, 0 as c_char];
    const s_string: [7]c_char = ['s' as c_char, 't' as c_char, 'r' as c_char, 'i' as c_char, 'n' as c_char, 'g' as c_char, 0 as c_char];
    var arg: ptr const c_char = null;
    var l: i32 = 0;
    unsafe {
        if (old != 0) {
            arg = (&s_string[0]) as ptr const c_char;
        } else {
            arg = (&s_other[0]) as ptr const c_char;
        }
        l = io.sprintf((&buf[0]) as ptr c_char, (&fmt[0]) as ptr const c_char, arg) as i32;
    }
    if (l != 12 || i != 1) {
        abort();
    }
    return 0;
}
