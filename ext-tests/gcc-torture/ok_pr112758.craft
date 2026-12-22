// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr112758.c
// tags: portable c89 needs-libc
// c-note: -__INT_MAX__ - 1 is written out; the large unsigned long long
// c-note: constants are u64 locals cast to c_ulonglong; reading the var
// c-note: global a and its sign-extending conversion are in unsafe.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = (0 - 2147483647) - 1;
fn main() -> i32 {
    var im: u64 = 2147483647;
    var lhs: c_ulonglong = ((0 as c_ulonglong) - (im as c_ulonglong)) - (1 as c_ulonglong);
    var rv: u64 = 2147483648;
    var rhs: c_ulonglong = rv as c_ulonglong;
    if (lhs == rhs) {
        var bv: u64 = 0xffff00ffffffffff;
        var b: c_ulonglong = bv as c_ulonglong;
        var av: i32 = 0;
        unsafe {
            av = ga;
        }
        var lhs2: c_ulonglong = b & (av as c_ulonglong);
        var ev: u64 = 0xffff00ff80000000;
        var exp: c_ulonglong = ev as c_ulonglong;
        if (lhs2 != exp) {
            abort();
        }
    }
    return 0;
}
