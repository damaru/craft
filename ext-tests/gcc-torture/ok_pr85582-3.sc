// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85582-3.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: noipa dropped. The __SIZEOF_INT128__ branch is concretised
// c-note: to the C fallback branch (S = long long, U = unsigned long
// c-note: long) because SafeC has no 128-bit integer type; with
// c-note: 64-bit halves the shift counts are 57, 25, 59, 31 and 29.
extern "C" {
    fn abort() -> void;
}
fn f1(x: c_ulonglong, y: i32) -> c_ulonglong {
    return x << (y & -2);
}
fn f2(x: c_longlong, y: i32) -> c_longlong {
    return x >> (y & -2);
}
fn f3(x: c_ulonglong, y: i32) -> c_ulonglong {
    return x >> (y & -2);
}
fn main() -> i32 {
    var a: c_ulonglong = (1 as c_ulonglong) << 57;
    if (f1(a, 5) != ((1 as c_ulonglong) << 61)) {
        abort();
    }
    var bval: c_longlong = (((257 as c_ulonglong) << 25)) as c_longlong;
    if (f1(bval as c_ulonglong, 32) != ((257 as c_ulonglong) << 57)) {
        abort();
    }
    if (f1(bval as c_ulonglong, 34) != ((257 as c_ulonglong) << 59)) {
        abort();
    }
    var cval: c_longlong = ((1 as c_ulonglong) << 63) as c_longlong;
    if ((f2(cval, 5) as c_ulonglong) != ((31 as c_ulonglong) << 59)) {
        abort();
    }
    if ((f2(cval, 32) as c_ulonglong) != (((0 as c_ulonglong) - 1) << 31)) {
        abort();
    }
    if ((f2(cval, 34) as c_ulonglong) != (((0 as c_ulonglong) - 1) << 29)) {
        abort();
    }
    if (f3(cval as c_ulonglong, 5) != ((1 as c_ulonglong) << 59)) {
        abort();
    }
    if (f3(cval as c_ulonglong, 32) != ((1 as c_ulonglong) << 31)) {
        abort();
    }
    if (f3(cval as c_ulonglong, 34) != ((1 as c_ulonglong) << 29)) {
        abort();
    }
    return 0;
}
