// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr119030.c
// tags: portable c89 needs-libc
// c-note: the long long global initializer is (0 - 0x20000) in c_longlong;
// c-note: the mask constant is written as c_longlong and converted to
// c-note: c_uint on return; reading the var global in main is in unsafe.
extern "C" {
    fn abort() -> void;
}
var gx: c_longlong = (0 as c_longlong) - (131072 as c_longlong);
fn foo(x: c_longlong) -> c_uint {
    return ((x & (32768 as c_longlong)) as c_uint);
}
fn bar(x: c_longlong) -> c_longlong {
    if (foo(x) != (0 as c_uint)) {
        return (0 as c_longlong) - (1000 as c_longlong);
    }
    return x >> 16;
}
fn main() -> i32 {
    var xv: c_longlong = 0;
    unsafe {
        xv = gx;
    }
    if (bar(xv) >= (0 as c_longlong)) {
        abort();
    }
    return 0;
}
