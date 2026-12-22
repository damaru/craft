// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59388.c
// tags: portable c89 needs-libc
// c-note: the 1-bit unsigned bit-field becomes a plain c_uint
// c-note: field (its value here is 0). The (0 < b.f) | b.f
// c-note: expression converts the comparison to an i32 0/1
// c-note: before the bitwise or. var global accesses are in
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
}
struct S { f: c_uint }
var a: i32 = 0;
var b: S = S { f: 0 };
fn main() -> i32 {
    var rv: i32 = 0;
    unsafe {
        var gt: i32 = if ((0 as c_uint) < b.f) { 1 } else { 0 };
        rv = gt | (b.f as i32);
        a = rv;
    }
    return rv;
}
