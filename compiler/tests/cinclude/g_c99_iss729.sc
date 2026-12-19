// q: Q65 Q73
// ISS-729 (TI-31/35/42/44/49/52): verify c99 table and limits.h probe expose
// common libc functions, stdio stream objects, and limits.h macro constants.
use io = cinclude("stdio.h");
use sl = cinclude("stdlib.h");
use st = cinclude("string.h");
use mh = cinclude("math.h");
use ct = cinclude("ctype.h");
use lim = cinclude("limits.h");

fn check_limits() -> c_int {
    var a: c_int = lim.CHAR_BIT;
    var b: c_int = lim.INT_MAX;
    var c: c_int = lim.INT_MIN;
    var d: c_uint = lim.UINT_MAX;
    if d == 0 {
        return c;
    }
    return a + (b - b);
}

fn check_stdio() -> ptr(io.FILE) {
    var _o: ptr(io.FILE) = unsafe { io.stdout };
    var _e: ptr(io.FILE) = unsafe { io.stderr };
    return unsafe { io.stdin };
}

fn check_stdlib(s: ptr const c_char, end: ptr ptr c_char) -> c_ulong {
    var _r: c_int = unsafe { sl.rand() };
    var _env: ptr c_char = unsafe { sl.getenv(s) };
    return unsafe { sl.strtoul(s, end, 10) };
}

fn check_string(d: ptr c_char, s: ptr const c_char, p: ptr const void, n: usize) -> c_int {
    var _mc: ptr void = unsafe { st.memchr(p, 0, n) };
    var _nc: ptr c_char = unsafe { st.strncpy(d, s, n) };
    var _sc: ptr c_char = unsafe { st.strcat(d, s) };
    var _se: ptr c_char = unsafe { st.strerror(0) };
    return unsafe { st.memcmp(p, p, n) };
}

fn check_math_ctype(x: f64, c: c_int) -> f64 {
    var _a: c_int = unsafe { ct.isascii(c) };
    return unsafe { mh.sin(x) + mh.cos(x) };
}
