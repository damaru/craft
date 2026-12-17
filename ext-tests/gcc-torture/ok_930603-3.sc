// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930603-3.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized (ptr c_uchar, i32); the switch
// c-note: becomes a match on the character codes 100 ('d') and 107
// c-note: ('k'); the 8-bit and 9-bit shifts on c_ulong are spelled as
// c-note: multiply/divide by the power of two; ptr indexing is in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(bp: ptr c_uchar, c: i32) -> c_ulong {
    var b: ptr c_uchar = bp;
    var v: c_ulong = 0 as c_ulong;
    match (c) {
        100 => {
            unsafe {
                v = ((b[0 as usize] as c_ulong) * (256 as c_ulong)) + (b[1 as usize] as c_ulong);
                v = v / (512 as c_ulong);
            }
        }
        107 => {
            unsafe {
                v = (b[3 as usize] as c_ulong) / (16 as c_ulong);
            }
        }
        default => { abort(); }
    }
    return v;
}
fn main() -> i32 {
    var buf: [4]c_char = [0, 0, 0, 0];
    buf[0] = 170 as c_char;
    buf[1] = 5 as c_char;
    unsafe {
        if (f((&buf[0]) as ptr c_uchar, 100) != (85 as c_ulong)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
