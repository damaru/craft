// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020503-1.c
// tags: portable c89 needs-libc
// c-note: the do-while loop becomes while true with an explicit break;
// c-note: pre-decrement pointer stores are sequenced as p = p - 1 then
// c-note: *p = ...; char buf is zero-initialised; all pointer work is
// c-note: inside unsafe.
use libc = cinclude("stdlib.h");
fn inttostr(i: c_long, buf: ptr c_char) -> ptr c_char {
    var ui: c_ulong = i as c_ulong;
    var p: ptr c_char = null;
    unsafe {
        p = buf + 127;
        *p = 0 as c_char;
        if (i < 0 as c_long) {
            ui = 0 - ui;
        }
        while (true) {
            p = p - 1;
            *p = (('0' as c_ulong) + (ui % (10 as c_ulong))) as c_char;
            ui = ui / (10 as c_ulong);
            if (ui == 0) {
                break;
            }
        }
        if (i < 0 as c_long) {
            p = p - 1;
            *p = '-' as c_char;
        }
        return p;
    }
}
fn main() -> i32 {
    var buf: [128]c_char = [0, ..];
    var p: ptr c_char = null;
    p = inttostr((-1) as c_long, (&buf[0]) as ptr c_char);
    unsafe {
        if (*p != '-' as c_char) {
            libc.abort();
        }
    }
    return 0;
}
