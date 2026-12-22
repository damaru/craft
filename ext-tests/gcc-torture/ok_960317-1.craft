// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960317-1.c
// tags: portable c89 needs-libc
// c-note: goto ab/auf is rewritten with structured returns: the
// c-note: first test returns 0, the second returns 1, and falling
// c-note: through also returns 0.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(bitcount: c_uint, mant: i32) -> i32 {
    var mask: i32 = (-1) << (bitcount as i32);
    if ((mant & (-mask)) == 0) {
        return 0;
    }
    if ((mant & (~mask)) != 0) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (f((0 as c_uint), -1) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
