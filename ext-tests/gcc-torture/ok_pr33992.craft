// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33992.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/always_inline attributes are dropped. The mask
// c-note: (1ULL << (63 - i)) is stepped by repeated division by 2
// c-note: starting from 2^63, composed from 16-bit chunks because
// c_ulonglong literals above i32 range are rejected. The *r read
// c-note: is inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn bar(i: c_ulonglong) -> void {
    if (i != (0 as c_ulonglong)) {
        abort();
    }
}
fn foo(r: ptr c_ulonglong) -> void {
    var i: i32 = 0;
    var half: c_ulonglong = (32768 as c_ulonglong) * (65536 as c_ulonglong);
    var maskv: c_ulonglong = half * (65536 as c_ulonglong) * (65536 as c_ulonglong);
    while (true) {
        var rv: c_ulonglong = 0 as c_ulonglong;
        unsafe {
            rv = *r;
        }
        if ((rv & maskv) != (0 as c_ulonglong)) {
            break;
        }
        maskv = maskv / (2 as c_ulonglong);
        i += 1;
    }
    bar(i as c_ulonglong);
}
fn do_test(r: ptr c_ulonglong) -> void {
    for (var i: i32 = 0; i < 2; i += 1) {
        foo(r);
    }
}
fn main() -> i32 {
    var half: c_ulonglong = (32768 as c_ulonglong) * (65536 as c_ulonglong);
    var r: c_ulonglong = half * (65536 as c_ulonglong) * (65536 as c_ulonglong) + (1 as c_ulonglong);
    do_test((&r) as ptr c_ulonglong);
    return 0;
}
