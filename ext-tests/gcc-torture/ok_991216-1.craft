// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991216-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: VALUE (0x123456789abcdefLL) is built as (0x12345678 * 65536 *
// c-note: 65536 + 0x9abcdef) in value64() because the large literal is
// c-note: rejected with E313; the #define macros become value64() and the
// c-note: const AFTER.
const AFTER: i32 = 0x55;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn value64() -> c_longlong {
    var hi: c_longlong = 0x12345678;
    var lo: c_longlong = 0x9abcdef;
    return hi * 65536 * 65536 + lo;
}
fn test1(a: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test2(a: i32, b: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test3(a: i32, b: i32, c: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || c != 3 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test4(a: i32, b: i32, c: i32, d: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || c != 3 || d != 4 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test5(a: i32, b: i32, c: i32, d: i32, e: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || c != 3 || d != 4 || e != 5 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test6(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || c != 3 || d != 4 || e != 5 || f != 6 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test7(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || c != 3 || d != 4 || e != 5 || f != 6 || g != 7 || value != value64() || after != AFTER) {
        abort();
    }
}
fn test8(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, value: c_longlong, after: i32) -> void {
    if (a != 1 || b != 2 || c != 3 || d != 4 || e != 5 || f != 6 || g != 7 || h != 8 || value != value64() || after != AFTER) {
        abort();
    }
}
fn main() -> i32 {
    test1(1, value64(), AFTER);
    test2(1, 2, value64(), AFTER);
    test3(1, 2, 3, value64(), AFTER);
    test4(1, 2, 3, 4, value64(), AFTER);
    test5(1, 2, 3, 4, 5, value64(), AFTER);
    test6(1, 2, 3, 4, 5, 6, value64(), AFTER);
    test7(1, 2, 3, 4, 5, 6, 7, value64(), AFTER);
    test8(1, 2, 3, 4, 5, 6, 7, 8, value64(), AFTER);
    exit(0);
    return 0;
}
