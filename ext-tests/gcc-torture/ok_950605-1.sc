// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950605-1.c
// tags: portable c89 needs-libc
// c-note: f(-1) converts -1 to unsigned char 255 (0xFF), which is
// c-note: passed directly as c_uchar.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(c: c_uchar) -> void {
    if (c != (0xff as c_uchar)) {
        abort();
    }
}
fn main() -> i32 {
    f((0xff as c_uchar));
    exit(0);
    return 0;
}
