// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950612-1.c
// tags: portable c89 needs-libc
// c-note: Ternaries become if expressions. Unsigned negation -diff in
// c-note: f2/f4 is 0 - diff in the unsigned type (wraparound is the C
// c-note: unsigned behaviour being tested). (signed int)diff and
// c-note: (signed long long)diff become as i32 / as c_longlong tests.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(diff: i32) -> c_uint {
    var ad: i32 = if (diff < 0) { 0 - diff } else { diff };
    return ad as c_uint;
}
fn f2(diff: c_uint) -> c_uint {
    var sd: i32 = diff as i32;
    var r: c_uint = if (sd < 0) { (0 as c_uint) - diff } else { diff };
    return r;
}
fn f3(diff: c_longlong) -> c_ulonglong {
    var nd: c_longlong = if (diff < (0 as c_longlong)) { (0 as c_longlong) - diff } else { diff };
    return nd as c_ulonglong;
}
fn f4(diff: c_ulonglong) -> c_ulonglong {
    var sd: c_longlong = diff as c_longlong;
    var r: c_ulonglong = if (sd < (0 as c_longlong)) { (0 as c_ulonglong) - diff } else { diff };
    return r;
}
fn main() -> i32 {
    for (var i: i32 = 0; i <= 10; i += 1) {
        if ((f1(i) as i32) != i) {
            abort();
        }
        if ((f1(0 - i) as i32) != i) {
            abort();
        }
        if ((f2(i as c_uint) as i32) != i) {
            abort();
        }
        if ((f2((0 - i) as c_uint) as i32) != i) {
            abort();
        }
        if ((f3(i as c_longlong) as i32) != i) {
            abort();
        }
        if ((f3((0 - i) as c_longlong) as i32) != i) {
            abort();
        }
        if ((f4(i as c_ulonglong) as i32) != i) {
            abort();
        }
        if ((f4((0 - i) as c_ulonglong) as i32) != i) {
            abort();
        }
    }
    exit(0);
    return 0;
}
