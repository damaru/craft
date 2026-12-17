// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000402-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if resolved for LP64: ULONG_MAX and ULONG_LONG_MAX are both
// c-note: 2^64-1, so the outer #if is false and ULONG_MAX equals
// c-note: 18446744073709551615ull, taking typedef unsigned long ull.
// c-note: #include <limits.h>/<stdio.h> are dropped (no macro or call
// c-note: remains). checkit is defined before main (C forward prototype);
// c-note: c_ulong literals are checked against the C99 minimum 32-bit
// c-note: unsigned range, so a/b's values are first written as local u64
// c-note: consts (0x1400000000, 0x80000000) and cast with as ull.
type ull = c_ulong;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn checkit(a: i32) -> void {
    if (a != 40) {
        abort();
    }
}
fn main() -> i32 {
    const a1: u64 = 0x1400000000;
    const b1: u64 = 0x80000000;
    const a: ull = a1 as ull;
    const b: ull = b1 as ull;
    const c: ull = a / b;
    const d: ull = (a1 as ull) / (b1 as ull);
    checkit(c as i32);
    checkit(d as i32);
    exit(0);
    return 0;
}
