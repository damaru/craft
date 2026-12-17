// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021120-3.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #if __SH64__ resolves to the empty LOC branch; register is dropped;
// c-note: __builtin_sprintf is rewritten to the cinclude sprintf, with the
// c-note: format string as a c_char array; ~1U and ~0U become ~ on c_uint.
use io = cinclude("stdio.h");
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(c: ptr c_char, x: c_uint, y: c_uint) -> c_uint {
    var fmt: [3]c_char = [37 as c_char, 100 as c_char, 0 as c_char];
    var z: c_uint = 0;
    io.sprintf(c, (&fmt[0]) as ptr const c_char, x / y);
    z = x + 1;
    return z / (y + 1);
}
fn main() -> i32 {
    var c: [16]c_char = [0, ..];
    var r: c_uint = 0;
    var expected: c_uint = 0;
    r = foo((&c[0]) as ptr c_char, ~(1 as c_uint), 4);
    expected = ~(0 as c_uint) / 5;
    if (r != expected) {
        abort();
    }
    exit(0);
    return 0;
}
