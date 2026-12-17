// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr84169.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: __attribute__((noipa)) dropped; T is concretised to the
// c-note: #else branch type c_ulonglong (unsigned __int128 has no SafeC
// c-note: spelling); __builtin_mul_overflow((unsigned char)h, -16, &h)
// c-note: is rewritten as the wrapping product assigned back to h;
// c-note: global b is in unsafe.
var b: c_ulonglong = 0 as c_ulonglong;
extern "C" {
    fn abort() -> void;
}
fn foo(c: c_ulonglong, d: c_ulonglong, e: c_ulonglong, f: c_ulonglong, g: c_ulonglong, var h: c_ulonglong) -> c_ulonglong {
    unsafe {
        var prod: c_longlong = ((h as c_uchar) as c_longlong) * ((0 as c_longlong) - (16 as c_longlong));
        h = prod as c_ulonglong;
        return b + h;
    }
}
fn main() -> i32 {
    var x: c_ulonglong = foo(0 as c_ulonglong, 0 as c_ulonglong, 0 as c_ulonglong, 0 as c_ulonglong, 0 as c_ulonglong, 4 as c_ulonglong);
    var expv: c_ulonglong = (0 as c_ulonglong) - (64 as c_ulonglong);
    if (x != expv) {
        abort();
    }
    return 0;
}
