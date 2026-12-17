// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931228-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameter without a type is int; declared var so the
// c-note: x &= updates work. Octal literals become decimal.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(var x: i32) -> i32 {
    x &= 4096;
    x &= 4095;
    x ^= 8191;
    x &= 8184;
    return x;
}
fn main() -> i32 {
    if (f(0 - 1) != 8184) {
        abort();
    }
    exit(0);
    return 0;
}
