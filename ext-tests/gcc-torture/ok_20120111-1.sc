// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20120111-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline dropped. <stdint.h> types map uint32_t->c_uint and
// c-note: uint64_t->c_ulonglong; the ULL literal is held in a u64 const and cast.
// c-note: arg > -3 compares against (c_ulonglong)-3 built by subtraction.
extern "C" {
    fn abort() -> void;
}
fn f0a(arg: c_ulonglong) -> c_uint {
    var neg3: c_ulonglong = 0 as c_ulonglong - 3 as c_ulonglong;
    var cmp: c_uint = if (arg > neg3) { 1 as c_uint } else { 0 as c_uint };
    return ~cmp;
}
fn main() -> i32 {
    const av: u64 = 12094370573988097329;
    var r1: c_uint = f0a(av as c_ulonglong);
    if (r1 != ~(0 as c_uint)) {
        abort();
    }
    return 0;
}
