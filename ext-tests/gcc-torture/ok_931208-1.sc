// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931208-1.c
// tags: portable c89 needs-libc
// c-note: K&R f() has implicit int return in C but returns an unsigned
// c-note: long; normalized to c_ulong.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f() -> c_ulong {
    var y: c_ulong = 1;
    var x: c_ulong = ((y * (8192 as c_ulong)) - (216 as c_ulong)) / (16 as c_ulong);
    return x;
}
fn main() -> i32 {
    if (f() != (498 as c_ulong)) {
        abort();
    }
    exit(0);
    return 0;
}
