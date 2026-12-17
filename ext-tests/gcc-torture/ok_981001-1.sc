// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/981001-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #define NG 0x100L becomes a c_ulong const (L suffix dropped);
// c-note: the c_long return values of sub are cast to i32 for a/b and
// c-note: back for the arithmetic; global flg accesses are in unsafe.
const NG: c_ulong = 0x100;
var flg: c_ulong = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn sub(n: i32) -> c_long {
    var a: i32 = 0;
    var b: i32 = 0;
    if (n >= 2) {
        if (n % 2 == 0) {
            a = sub(n / 2) as i32;
            return ((a as c_long) + (2 as c_long) * sub(n / 2 - 1)) * (a as c_long);
        } else {
            a = sub(n / 2 + 1) as i32;
            b = sub(n / 2) as i32;
            return (a as c_long) * (a as c_long) + (b as c_long) * (b as c_long);
        }
    } else {
        return n as c_long;
    }
}
fn main() -> i32 {
    var ftest: c_ulong = 0;
    if (sub(30) != (832040 as c_long)) {
        unsafe {
            flg = flg | NG;
        }
    }
    unsafe {
        ftest = flg;
    }
    if (ftest != 0) {
        abort();
    }
    exit(0);
    return 0;
}
