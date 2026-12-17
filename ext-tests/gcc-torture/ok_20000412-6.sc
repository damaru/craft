// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000412-6.c
// tags: portable c89 needs-libc
// c-note: global buf is never written and becomes const; buf + 3 is
// c-note: (&buf[3]). The pointer walk and comparison in bug are inside
// c-note: unsafe; tmp++ is tmp = tmp + 1; value wraps through c_ushort
// c-note: and is declared var because the parameter is assigned in the loop.
const buf: [5]c_ushort = [1, 4, 16, 64, 256];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn bug(var value: c_ushort, buffer: ptr c_ushort, bufend: ptr c_ushort) -> c_uint {
    unsafe {
        var tmp: ptr c_ushort = buffer;
        while (tmp < bufend) {
            value = (value - *tmp) as c_ushort;
            tmp = tmp + 1;
        }
        return value as c_uint;
    }
}
fn main() -> i32 {
    if (bug(512, (&buf[0]) as ptr c_ushort, (&buf[3]) as ptr c_ushort) != 491) {
        abort();
    }
    exit(0);
    return 0;
}
