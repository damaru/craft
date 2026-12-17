// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931018-1.c
// tags: portable c89 needs-libc
// c-note: 0xdeadbeefL is composed from 16-bit chunks (large literals
// c-note: exceed the c_ulong literal range, E313). The global array a
// c-note: is renamed arr_a (the K&R param a would shadow it) and kept
// c-note: zero-filled; the extern const v becomes deadbeef().
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var arr_a: [4096]c_uint = [0, ..];
fn deadbeef() -> c_ulong {
    return (0xdead as c_ulong) * (65536 as c_ulong) + (0xbeef as c_ulong);
}
fn f(a_val: c_ulong) -> void {
    if (a_val != deadbeef()) {
        abort();
    }
}
fn main() -> i32 {
    f(deadbeef());
    f(deadbeef());
    exit(0);
    return 0;
}
