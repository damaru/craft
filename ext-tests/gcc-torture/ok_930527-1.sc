// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930527-1.c
// tags: portable c89 needs-libc
// c-note: K&R f(unsigned char) normalized to (c_uchar); the expression
// c-note: is evaluated in i32 with parentheses separating the | and ^
// c-note: operators, as SafeC requires.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: c_uchar) -> i32 {
    return (0x50 | ((x as i32) >> 4)) ^ 0xff;
}
fn main() -> i32 {
    if (f(0 as c_uchar) != 0xaf) {
        abort();
    }
    exit(0);
    return 0;
}
