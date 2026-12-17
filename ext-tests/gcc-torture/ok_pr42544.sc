// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42544.c
// tags: portable c89 needs-libc
// c-note: sizeof(c_longlong) == sizeof(c_uint) type-checks and is
// c-note: kept (no xfail: check passes). 0x100000000 exceeds i32
// c-note: literal range (E313), so it is composed through a u64
// c-note: const and cast to c_ulonglong; the signed short -1 is
// c-note: converted via c_uint as in C.
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    const big: u64 = 0x100000000;
    var s: c_short = 0 - 1;
    if (sizeof(c_longlong) == sizeof(c_uint)) {
        return 0;
    }
    if (((s as c_uint) as c_ulonglong) >= (big as c_ulonglong)) {
        abort();
    }
    return 0;
}
