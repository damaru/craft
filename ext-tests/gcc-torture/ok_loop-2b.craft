// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-2b.c
// tags: portable c89 needs-libc needs-cpp
// c-note: <limits.h> is resolved by hand (INT_MAX is 2147483647 for
// c-note: i32); the for loop is a while loop over a var parameter; the
// c-note: &a[i] == &a[1] test is evaluated on local pointers built
// c-note: inside unsafe; global array accesses are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const int_max: i32 = 2147483647;
var a: [2]i32 = [0, ..];
fn f(var i: i32) -> void {
    var pi: ptr i32 = null;
    var p1: ptr i32 = null;
    while (i < int_max) {
        unsafe {
            a[i] = -2;
            pi = (&a[i]) as ptr i32;
            p1 = (&a[1]) as ptr i32;
        }
        if (pi == p1) {
            break;
        }
        i += 1;
    }
}
fn main() -> i32 {
    unsafe {
        a[0] = 0;
        a[1] = 0;
    }
    f(0);
    var v0: i32 = 0;
    var v1: i32 = 0;
    unsafe {
        v0 = a[0];
        v1 = a[1];
    }
    if (v0 != -2 || v1 != -2) {
        abort();
    }
    exit(0);
    return 0;
}
