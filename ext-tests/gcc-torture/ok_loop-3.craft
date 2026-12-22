// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-3.c
// tags: portable c89 needs-libc needs-cpp
// c-note: <limits.h> is resolved by hand (INT_MAX is 2147483647); K&R
// c-note: g/f are normalised to typed fns returning 0 (C falls off the
// c-note: end); the do/while(--i > 0) is sequenced (body, i -= 1, test);
// c-note: (unsigned)i * INT_MAX is c_uint arithmetic with INT_MAX cast
// c-note: from the i32 const, then cast back to i32 for the / 2.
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
        var u: c_uint = (i as c_uint) * (int_max as c_uint);
        g((u as i32) / 2);
        i -= 1;
        if (!(i > 0)) {
            break;
        }
    }
    return 0;
}
fn main() -> i32 {
    f(4);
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
