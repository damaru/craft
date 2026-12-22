// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bf-sign-1.c
// tags: portable c89 needs-libc
// c-note: 3-bit fields become plain fields: s/i are i32 (the assigned -1 fits
// c-note: both signed and unsigned 3-bit readings the test accepts for i),
// c-note: u is c_uint masked to 3 bits on assignment, so -1 reads back 7.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct bf_s { s: i32, u: c_uint, i: i32 }
fn main() -> i32 {
    var x: bf_s = bf_s { s: 0, u: 0 as c_uint, i: 0 };
    x.s = -1;
    x.u = ((0 as c_uint) - (1 as c_uint)) & (7 as c_uint);
    x.i = -1;
    if (x.u != (7 as c_uint)) {
        abort();
    }
    if (x.s != -1) {
        abort();
    }
    if (x.i != -1 && x.i != 7) {
        abort();
    }
    exit(0);
    return 0;
}
