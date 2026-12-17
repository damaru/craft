// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/signext.c
// tags: portable c89 needs-libc
// c-note: dg option line dropped. K&R definitions are normalized
// c-note: to typed parameters (p and qa are implicit int). printf
// c-note: comes from cinclude stdio.h; casts are explicit as casts.
use io = cinclude("stdio.h");
fn longprint(x: c_longlong) -> void {
    var hi: c_uint = ((x as c_ulonglong) >> (32 as c_ulonglong)) as c_uint;
    var lo: c_uint = (x as c_ulonglong) as c_uint;
    io.printf(" %d, %d\n", hi, lo);
}
fn k_min(p: i32, qa: i32, d: i32) -> void {
    var s: i32 = 1;
    var x: c_longlong = 0;
    if (s >= d) {
        s -= d;
    }
    x = (((8 * s) % 3) as c_longlong + (qa as c_longlong)) % (d as c_longlong);
    longprint(x);
}
fn main() -> i32 {
    k_min(100003, -600017, 3);
    return 0;
}