// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-3b.c
// tags: portable c89 needs-libc needs-cpp
// c-note: <limits.h> is resolved by hand (INT_MAX is 2147483647);
// c-note: K&R g/f are normalised to typed fns returning 0; the
// c-note: do { g(i * 4); i -= INT_MAX / 8; } while (i > 0) loop is
// c-note: sequenced as a while(true) loop with a trailing test; the
// c-note: main call keeps the C evaluation order (INT_MAX / 8) * 4.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
const int_max: i32 = 2147483647;
var n: i32 = 0;
fn g(i: i32) -> i32 {
    unsafe {
        n = n + 1;
    }
    return 0;
}
fn f(m: i32) -> i32 {
    var i: i32 = m;
    while (true) {
        g(i * 4);
        i -= int_max / 8;
        if (!(i > 0)) {
            break;
        }
    }
    return 0;
}
fn main() -> i32 {
    f((int_max / 8) * 4);
    var nv: i32 = 0;
    unsafe {
        nv = n;
    }
    if (nv != 4) {
        abort();
    }
    exit(0);
    return 0;
}
