// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030221-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: string literal kept as c_char bytes; __builtin_strlen becomes
// c-note: cinclude strlen; *p++ = value is sequenced as store then p += 1;
// c-note: p - buf is computed as a usize difference.
use string = cinclude("string.h");
extern "C" {
    fn abort() diverges;
}
fn main() -> i32 {
    var buf: [16]c_char = [49 as c_char, 50 as c_char, 51 as c_char, 52 as c_char, 53 as c_char, 54 as c_char, 55 as c_char, 56 as c_char, 57 as c_char, 48 as c_char, 0 as c_char, ..];
    var base: ptr c_char = (&buf[0]) as ptr c_char;
    var p: ptr c_char = base;
    unsafe {
        var val: c_char = string.strlen((&buf[0]) as ptr const c_char) as c_char;
        *p = val;
        p = p + 1;
        var d: usize = (p as usize) - (base as usize);
        if ((buf[0] as i32) != 10 || d != 1) {
            abort();
        }
    }
    return 0;
}
