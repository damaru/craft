// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961206-1.c
// tags: portable c89 needs-libc
// c-note: unsigned long long maps to c_ulonglong. The 0x80000000
// c-note: and 0x7fffffff bounds are composed from smaller literals
// c-note: (32768 * 65536 and 32767 * 65536 + 65535) because large
// c-note: literals are rejected for c_ulonglong.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn sub1(i: c_ulonglong) -> i32 {
    var hi: c_ulonglong = (32768 as c_ulonglong) * (65536 as c_ulonglong);
    if (i < hi) {
        return 1;
    } else {
        return 0;
    }
}
fn sub2(i: c_ulonglong) -> i32 {
    var mx: c_ulonglong = (32767 as c_ulonglong) * (65536 as c_ulonglong) + (65535 as c_ulonglong);
    if (i <= mx) {
        return 1;
    } else {
        return 0;
    }
}
fn sub3(i: c_ulonglong) -> i32 {
    var hi: c_ulonglong = (32768 as c_ulonglong) * (65536 as c_ulonglong);
    if (i >= hi) {
        return 0;
    } else {
        return 1;
    }
}
fn sub4(i: c_ulonglong) -> i32 {
    var mx: c_ulonglong = (32767 as c_ulonglong) * (65536 as c_ulonglong) + (65535 as c_ulonglong);
    if (i > mx) {
        return 0;
    } else {
        return 1;
    }
}
fn main() -> i32 {
    var hi: c_ulonglong = (32768 as c_ulonglong) * (65536 as c_ulonglong);
    if (sub1(hi) != 0) {
        abort();
    }
    if (sub2(hi) != 0) {
        abort();
    }
    if (sub3(hi) != 0) {
        abort();
    }
    if (sub4(hi) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
