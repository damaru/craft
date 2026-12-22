// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/980608-1.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: -fgnu89-inline is dropped; va_list/va_start/va_arg/va_end are
// c-note: concretized: debug takes the six int arguments explicitly
// c-note: (101..106) and checks them in order, as the va_arg sequence
// c-note: did for the single call in main.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f1(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32, n: i32, o: i32) -> void {
    return;
}
fn debug(msg: ptr const c_char, v0: i32, v1: i32, v2: i32, v3: i32, v4: i32, v5: i32) -> void {
    f1(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    if (v0 != 101) {
        abort();
    }
    if (v1 != 102) {
        abort();
    }
    if (v2 != 103) {
        abort();
    }
    if (v3 != 104) {
        abort();
    }
    if (v4 != 105) {
        abort();
    }
    if (v5 != 106) {
        abort();
    }
}
fn main() -> i32 {
    var fmt: [20]c_char = ['%' as c_char, 'd' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, ' ' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, ' ' as c_char, '%' as c_char, 'd' as c_char, '\n' as c_char, 0];
    debug((&fmt[0]) as ptr const c_char, 101, 102, 103, 104, 105, 106);
    exit(0);
    return 0;
}
