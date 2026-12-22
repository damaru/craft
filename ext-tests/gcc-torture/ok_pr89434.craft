// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr89434.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the size guard branch is taken; __builtin_mul_overflow
// c-note: (-1, g, &x) is rewritten as the i64 product -1 * g (g is
// c-note: the long global, always 0) truncated to c_uint x; the
// c-note: overflow result is unused in C. The expected constant is
// c-note: spelled (0 as c_ulonglong) - arg with arg composed
// c-note: from u32 halves (E313 on the plain hex literal).
extern "C" {
    fn abort() -> void;
}
var g: c_long = 0 as c_long;
fn foo(u: c_ulonglong) -> c_ulonglong {
    var uv: c_ulonglong = u;
    var gv: c_long = 0 as c_long;
    unsafe {
        gv = g;
    }
    var prod: i64 = (0 - 1) * (gv as i64);
    var x: c_uint = prod as c_uint;
    if ((uv as c_uint) < ((x as c_ushort) as c_uint)) {
        uv |= (x as c_ulonglong);
    }
    return (x as c_ulonglong) - uv;
}
fn main() -> i32 {
    var arg: c_ulonglong = ((((2 as u64) << 32) | (0x22222222 as u64)) as c_ulonglong);
    var x: c_ulonglong = foo(arg);
    if (x != ((0 as c_ulonglong) - arg)) {
        abort();
    }
    return 0;
}
