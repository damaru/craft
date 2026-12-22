// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20230509-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __builtin_unreachable() guards are dropped (the calls are in
// c-note: range; a < 0 is false for unsigned a and a > 30 never happens);
// c-note: __attribute__((noipa)) dropped, __builtin_abort becomes
// c-note: abort(); main gets a trailing return 0 (C falls off main).
extern "C" {
    fn abort() -> void;
}
fn f(a: c_uint, b: i32) -> i32 {
    var t: i32 = a as i32;
    if (b != 0) {
        t = 100;
    } else if (a != (0 as c_uint)) {
        t = a as i32;
    } else {
        t = 1;
    }
    return t;
}
fn main() -> i32 {
    if (f(0, 0) != 1) {
        abort();
    }
    if (f(1, 0) != 1) {
        abort();
    }
    if (f(0, 1) != 100) {
        abort();
    }
    if (f(1, 0) != 1) {
        abort();
    }
    if (f(30, 0) != 30) {
        abort();
    }
    return 0;
}
