// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20111212-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline/noclone and the packed attribute dropped (packed layout is not
// c-note: asserted; sizeof(event) is 4 either way). __builtin_memcpy rewritten as
// c-note: little-endian byte compose/write-back of the sec field; __builtin_memset
// c-note: (zeroing) is the union initializer. Anonymous structs/unions get names.
struct event_sent { sec: c_uint }
struct event { sent: event_sent }
union ubuf { buf: [5]c_char, align: i32 }
fn frob_entry(buf: ptr c_char) -> void {
    var bp: ptr c_char = buf;
    unsafe {
        var sec: c_uint = ((bp[0] as c_uchar) as c_uint) + (((bp[1] as c_uchar) as c_uint) << (8 as c_uint)) + (((bp[2] as c_uchar) as c_uint) << (16 as c_uint)) + (((bp[3] as c_uchar) as c_uint) << (24 as c_uint));
        if (sec < 64 as c_uint) {
            sec = 0 as c_uint - 1 as c_uint;
            bp[0] = (sec as c_uchar) as c_char;
            bp[1] = ((sec >> (8 as c_uint)) as c_uchar) as c_char;
            bp[2] = ((sec >> (16 as c_uint)) as c_uchar) as c_char;
            bp[3] = ((sec >> (24 as c_uint)) as c_uchar) as c_char;
        }
    }
    return;
}
fn main() -> i32 {
    var u: ubuf = ubuf { buf: [0 as c_char, ..] };
    unsafe {
        var bp: ptr c_char = (&u.buf[1]) as ptr c_char;
        frob_entry(bp);
    }
    return 0;
}
