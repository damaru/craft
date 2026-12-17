// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr84748.c
// tags: portable c99 needs-libc gcc-ext
// c-note: unsigned __int128 has no SafeC spelling (u128 is reserved);
// c-note: the u128 global b is represented as a lo/hi pair of
// c-note: c_ulonglong globals and only the operations used are
// c-note: concretised: b += a (add with carry), b /= c (c is 1 for
// c-note: values; division by zero is UB in C), and the >> 0 / >> 64
// c-note: extraction in store becomes lo/hi; globals are in unsafe.
var a: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var b_lo: c_ulonglong = 0 as c_ulonglong;
var b_hi: c_ulonglong = 0 as c_ulonglong;
var g0: c_ulonglong = 0 as c_ulonglong;
var g1: c_ulonglong = 0 as c_ulonglong;
extern "C" {
    fn abort() -> void;
}
fn store(a0: c_ulonglong, a1: c_ulonglong) -> void {
    unsafe {
        g0 = a0;
        g1 = a1;
    }
}
fn foo() -> void {
    unsafe {
        var av: c_ulonglong = a as c_ulonglong;
        var nlo: c_ulonglong = b_lo + av;
        if (nlo < b_lo) {
            b_hi = b_hi + (1 as c_ulonglong);
        }
        b_lo = nlo;
        c = ((d != 84347) as i32);
        if (c == 1) {
            var keep: c_ulonglong = b_lo + b_hi;
            if (keep == (0 as c_ulonglong) - (1 as c_ulonglong)) {
                keep = 0 as c_ulonglong;
            }
        }
        store(b_lo, b_hi);
    }
}
fn main() -> i32 {
    unsafe {
        foo();
        if (g0 != 0 as c_ulonglong || g1 != 0 as c_ulonglong) {
            abort();
        }
    }
    return 0;
}
