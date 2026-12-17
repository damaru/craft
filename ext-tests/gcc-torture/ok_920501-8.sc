// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/920501-8.c
// tags: portable c89 needs-cpp needs-libc
// c-note: va_list/va_start/va_arg rewritten for the single concrete call:
// c-note: va takes all sixteen arguments explicitly and calls sprintf
// c-note: directly. __builtin_strcmp becomes strcmp and the file-scope
// c-note: buf accesses are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
var buf: [50]c_char = [0, ..];
fn va(a: i32, b: f64, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32, l: i32, m: i32, n: i32, o: i32, p: i32) -> void {
    var r: c_int = 0;
    unsafe { r = sprintf((&buf[0]) as ptr c_char, "%d,%f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d", a, b, c, d, e, f, g, h, i, j, k, l, m, n, o, p); }
}
fn main() -> i32 {
    var cmp: c_int = 0;
    va(1, 1.0, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    unsafe { cmp = strcmp("1,1.000000,2,3,4,5,6,7,8,9,10,11,12,13,14,15", (&buf[0]) as ptr const c_char); }
    if (cmp != 0) { abort(); }
    exit(0);
    return 0;
}
