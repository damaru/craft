// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991202-2.c
// tags: portable c89 needs-libc
// c-note: unsigned long becomes c_ulong; the return value is converted
// c-note: with as i32.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn f1() -> i32 {
    var x: c_ulong = 0;
    var y: c_ulong = 1;
    x = ((y * 8192) - 216) % 16;
    return x as i32;
}
fn main() -> i32 {
    if (f1() != 8) {
        abort();
    }
    exit(0);
    return 0;
}
