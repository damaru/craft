// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20141125-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noinline,noclone)) dropped and __builtin_abort
// c-note: becomes abort(); large ull constants are passed through a u64
// c-note: wrapper because literals above i32 max are rejected when cast;
// c-note: the mask is built in a c_ulonglong local.
extern "C" {
    fn abort() -> void;
}
fn u(x: u64) -> c_longlong {
    return x as c_longlong;
}
fn f(a: c_longlong) -> i32 {
    var mask: c_ulonglong = 0x3ffffffffffffff;
    if (((a as c_ulonglong) & mask) != 0) {
        return 1;
    }
    return 1024;
}
fn main() -> i32 {
    if (f(u(0x48375d8000000000)) != 1) {
        abort();
    }
    if (f(u(0xfc00000000000000)) != 1024) {
        abort();
    }
    return 0;
}
