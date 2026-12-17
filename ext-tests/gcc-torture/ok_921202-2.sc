// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921202-2.c
// tags: portable c99 needs-libc
// c-note: The LL argument goes through a u64 local (E313 in c_longlong
// c-note: literals); x >>= 8 becomes an explicit shift. 0xCD is 205.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn f(var x: c_longlong) -> i32 {
    x = x >> 8;
    var r: c_longlong = x & 255;
    return r as i32;
}
fn main() -> i32 {
    var av: u64 = 0x0123456789abcdef;
    if (f(av as c_longlong) != 205) { abort(); }
    exit(0);
    return 0;
}
