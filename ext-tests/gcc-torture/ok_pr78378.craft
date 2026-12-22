// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr78378.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) dropped; the
// c-note: <<= 41 shift is rewritten as multiplication by 2^41
// c-note: held in a u64 local (the literal outranks narrower
// c-note: contexts).
extern "C" {
    fn abort() -> void;
}
fn foo(var x: c_ulonglong) -> c_ulonglong {
    var p2u: u64 = 2199023255552;
    var p2: c_ulonglong = p2u as c_ulonglong;
    x = x * p2;
    x = x / (232 as c_ulonglong);
    var lo: c_ushort = x as c_ushort;
    return ((1 as c_ulonglong) + (lo as c_ulonglong));
}
fn main() -> i32 {
    var x: c_ulonglong = foo(1);
    if (x != (0x2c24 as c_ulonglong)) {
        abort();
    }
    return 0;
}
