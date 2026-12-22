// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/vrp-6.c
// tags: portable c89 needs-libc
// c-note: the C functions test01/test02 keep their names.
// 0x80000000 is composed as 32768*32768*2 in c_uint (literals above
// c-note: i32 max are rejected even cast to c_uint); UINT_MAX - 15U is
// c-note: (0 as c_uint) - 15. main takes no arguments (unused).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn test01(a: c_uint, b: c_uint) -> void {
    if (a < 5) {
        abort();
    }
    if (b < 5) {
        abort();
    }
    if ((a - b) != 5) {
        abort();
    }
}
fn test02(a: c_uint, b: c_uint) -> void {
    if (a >= 12) {
        if (b > 15) {
            if ((a - b) < ((0 as c_uint) - (15 as c_uint))) {
                abort();
            }
        }
    }
}
fn main() -> i32 {
    var x: c_uint = (32768 as c_uint) * (32768 as c_uint) * (2 as c_uint);
    test01(x + 5, x);
    test02(14, 16);
    exit(0);
    return 0;
}
