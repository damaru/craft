// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85582-2.c
// tags: portable c99 needs-libc gcc-ext needs-cpp
// c-note: noipa dropped. The __SIZEOF_INT128__ branch is concretised
// c-note: to the C fallback branch (S = long long, U = unsigned long
// c-note: long) because SafeC has no 128-bit integer type; CHAR_BIT
// c-note: and sizes are 64-bit there, so shifts use literals 57, 61,
// c-note: 63 and 59 for bits-7, bits-3, bits-1 and bits-5.
extern "C" {
    fn abort() -> void;
}
fn f1(var x: c_longlong, y: i32) -> c_longlong {
    x = x << (y & 5);
    x += y as c_longlong;
    return x;
}
fn f2(var x: c_longlong, y: i32) -> c_longlong {
    x = x >> (y & 5);
    x += y as c_longlong;
    return x;
}
fn f3(var x: c_ulonglong, y: i32) -> c_ulonglong {
    x = x >> (y & 5);
    x += y as c_ulonglong;
    return x;
}
fn main() -> i32 {
    var a: c_longlong = (1 as c_longlong) << 57;
    var b: c_longlong = f1(a, 12);
    if (b != (((1 as c_longlong) << 61) + 12)) {
        abort();
    }
    var cval: c_longlong = ((1 as c_ulonglong) << 63) as c_longlong;
    var dval: c_longlong = f2(cval, 12);
    if ((dval as c_ulonglong) != ((((31 as c_ulonglong) << 59)) + 12)) {
        abort();
    }
    var e: c_ulonglong = (1 as c_ulonglong) << 63;
    var f: c_ulonglong = f3(cval as c_ulonglong, 12);
    if (f != (((1 as c_ulonglong) << 59) + 12)) {
        abort();
    }
    return 0;
}
