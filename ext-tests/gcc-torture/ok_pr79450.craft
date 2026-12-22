// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79450.c
// tags: portable c89 needs-libc
// c-note: do-while becomes while (true) with a break test (c-note per
// c-note: TRANSLATION.md); x is a var parameter; !y and the x < y test
// c-note: use explicit conversions.
extern "C" {
    fn abort() -> void;
}
fn foo(var x: c_uchar, y: c_ulonglong) -> c_uint {
    while (true) {
        var ny: i32 = ((y == 0 as c_ulonglong) as i32);
        x = x & (ny as c_uchar);
        x = x % (24 as c_uchar);
        if (!((x as c_ulonglong) < y)) {
            break;
        }
    }
    return (x as c_uint) + (y as c_uint);
}
fn main() -> i32 {
    var x: c_uint = foo(1 as c_uchar, 0 as c_ulonglong);
    if (x != 1 as c_uint) {
        abort();
    }
    return 0;
}
