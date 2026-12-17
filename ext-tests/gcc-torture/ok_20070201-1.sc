// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070201-1.c
// tags: portable c89 needs-libc
// c-note: sprintf comes from cinclude <stdio.h>; the format literal
// c-note: becomes a c_char array so it can be passed as ptr const
// c-note: c_char; the p++ argument increment is sequenced before the
// c-note: call, passing the old pointer value as C does.
use io = cinclude("stdio.h");
extern "C" {
    fn abort() -> void;
}
fn foo(buf: ptr c_char, var p: ptr c_char) -> ptr c_char {
    var fmt: [6]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0];
    unsafe {
        var oldp: ptr c_char = p;
        p = p + 1;
        io.sprintf(buf, (&fmt[0]) as ptr const c_char, oldp);
    }
    return p;
}
fn main() -> i32 {
    var buf: [6]c_char = [0, ..];
    var r: ptr c_char = null;
    unsafe {
        r = foo((&buf[0]) as ptr c_char, (&buf[2]) as ptr c_char);
        if (r != ((&buf[3]) as ptr c_char)) {
            abort();
        }
    }
    return 0;
}
