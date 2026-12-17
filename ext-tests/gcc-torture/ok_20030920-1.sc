// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030920-1.c
// tags: portable c89 needs-libc
// c-note: the "\x7f\xff" string is a named c_char array (0xff as -1); the
// c-note: cast to unsigned char pointer, dereference reads and pointer
// c-note: increment are inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var hicount: i32 = 0;
    var strbuf: [3]c_char = [127 as c_char, (0 - 1) as c_char, 0 as c_char];
    var c: ptr c_uchar = null;
    unsafe {
        c = (&strbuf[0]) as ptr c_uchar;
        while (true) {
            if (*c == (0 as c_uchar)) {
                break;
            }
            if ((*c as c_uint) >= (128 as c_uint)) {
                hicount += 1;
            }
            c = c + 1;
        }
    }
    if (hicount != 1) {
        abort();
    }
    return 0;
}
