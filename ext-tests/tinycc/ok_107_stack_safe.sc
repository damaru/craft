// source: refs/tinycc/tests/tests2/107_stack_safe.c
// tags: portable c89 needs-libc
// run: 1 2 3 4
// c-note: (unsigned long long)a / 1.0 is spelled with explicit
// c-note: conversions to double and back to c_ulonglong.
use io = cinclude("stdio.h");
fn func_ull_ull(l1: c_ulonglong, l2: c_ulonglong) -> void {
}
fn main() -> i32 {
    var a: i32 = 1;
    var b: i32 = 2;
    var c: i32 = 3;
    var d: i32 = 4;
    func_ull_ull((((a as c_ulonglong) as f64) / 1.0) as c_ulonglong, (((b as c_ulonglong) as f64) / 1.0) as c_ulonglong);
    io.printf("%d %d %d %d", a, b, c, d);
    return 0;
}
