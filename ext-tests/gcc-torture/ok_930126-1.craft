// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930126-1.c
// tags: portable c89 needs-libc
// c-note: C bit-fields a:8 and b:32 become plain c_ulonglong fields
// c-note: (12 and 0xcdef1234 fit in the declared widths); struct tag s
// c-note: is renamed S. The literal 0xcdef1234 exceeds the checker
// c-note: range, so it is composed from 16-bit chunks.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct S { a: c_ulonglong, b: c_ulonglong }
fn f(x_in: S) -> S {
    var x: S = x_in;
    x.b = ((52719 as c_ulonglong) * (65536 as c_ulonglong)) + (4660 as c_ulonglong);
    return x;
}
fn main() -> i32 {
    var iv: S = S { a: 0 as c_ulonglong, b: 0 as c_ulonglong };
    var bv: c_ulonglong = ((52719 as c_ulonglong) * (65536 as c_ulonglong)) + (4660 as c_ulonglong);
    iv.a = 12 as c_ulonglong;
    iv = f(iv);
    if (iv.a != (12 as c_ulonglong) || iv.b != bv) {
        abort();
    }
    exit(0);
    return 0;
}
