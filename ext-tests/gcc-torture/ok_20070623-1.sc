// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20070623-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __attribute__((noinline)) is dropped; INT_MIN/INT_MAX from
// c-note: <limits.h> become local literals (INT_MIN built as
// c-note: -2147483647 - 1); ~0U becomes 0 - 1 in c_uint; -(cond) becomes
// c-note: an explicit -1/0 return.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn nge(a: i32, b: i32) -> i32 {
    if (a >= b) {
        return -1;
    }
    return 0;
}
fn ngt(a: i32, b: i32) -> i32 {
    if (a > b) {
        return -1;
    }
    return 0;
}
fn nle(a: i32, b: i32) -> i32 {
    if (a <= b) {
        return -1;
    }
    return 0;
}
fn nlt(a: i32, b: i32) -> i32 {
    if (a < b) {
        return -1;
    }
    return 0;
}
fn neq(a: i32, b: i32) -> i32 {
    if (a == b) {
        return -1;
    }
    return 0;
}
fn nne(a: i32, b: i32) -> i32 {
    if (a != b) {
        return -1;
    }
    return 0;
}
fn ngeu(a: c_uint, b: c_uint) -> i32 {
    if (a >= b) {
        return -1;
    }
    return 0;
}
fn ngtu(a: c_uint, b: c_uint) -> i32 {
    if (a > b) {
        return -1;
    }
    return 0;
}
fn nleu(a: c_uint, b: c_uint) -> i32 {
    if (a <= b) {
        return -1;
    }
    return 0;
}
fn nltu(a: c_uint, b: c_uint) -> i32 {
    if (a < b) {
        return -1;
    }
    return 0;
}
fn main() -> i32 {
    var mn: i32 = -2147483647 - 1;
    var mx: i32 = 2147483647;
    var umax: c_uint = (0 as c_uint) - (1 as c_uint);
    if (nge(mn, mx) != 0) {
        abort();
    }
    if (nge(mx, mn) != -1) {
        abort();
    }
    if (ngt(mn, mx) != 0) {
        abort();
    }
    if (ngt(mx, mn) != -1) {
        abort();
    }
    if (nle(mn, mx) != -1) {
        abort();
    }
    if (nle(mx, mn) != 0) {
        abort();
    }
    if (nlt(mn, mx) != -1) {
        abort();
    }
    if (nlt(mx, mn) != 0) {
        abort();
    }
    if (neq(mn, mx) != 0) {
        abort();
    }
    if (neq(mx, mn) != 0) {
        abort();
    }
    if (nne(mn, mx) != -1) {
        abort();
    }
    if (nne(mx, mn) != -1) {
        abort();
    }
    if (ngeu(0 as c_uint, umax) != 0) {
        abort();
    }
    if (ngeu(umax, 0 as c_uint) != -1) {
        abort();
    }
    if (ngtu(0 as c_uint, umax) != 0) {
        abort();
    }
    if (ngtu(umax, 0 as c_uint) != -1) {
        abort();
    }
    if (nleu(0 as c_uint, umax) != -1) {
        abort();
    }
    if (nleu(umax, 0 as c_uint) != 0) {
        abort();
    }
    if (nltu(0 as c_uint, umax) != -1) {
        abort();
    }
    if (nltu(umax, 0 as c_uint) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
