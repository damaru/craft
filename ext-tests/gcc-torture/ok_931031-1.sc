// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/931031-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: The #if __INT_MAX__ < 2147483647 branch is not taken (32-bit
// c-note: int), so the #else branch is kept. The 32-bit bit-field x is
// c-note: a plain i32 field holding the same signed view (-1 stays -1);
// c-note: the 1-bit y is a plain c_uint and is never used.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct foo_s { y: c_uint, x: i32 }
fn f(x: foo_s) -> i32 {
    var t: i32 = x.x;
    if (t < 0) {
        return 1;
    }
    return t + 1;
}
fn main() -> i32 {
    var x: foo_s = foo_s { y: 0, x: 0 };
    x.x = 0 - 1;
    if (f(x) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
