// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921218-1.c
// tags: portable c89 needs-libc
// c-note: the string literal "\377" becomes a [2]c_char array holding
// c-note: 255 then 0; its first byte is converted to c_uchar as in C.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> c_uchar {
    var s: [2]c_char = [(255 as c_char), 0];
    return s[0] as c_uchar;
}
fn main() -> i32 {
    if (f() != (255 as c_uchar)) {
        abort();
    }
    exit(0);
    return 0;
}
