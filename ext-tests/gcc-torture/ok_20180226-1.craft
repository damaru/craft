// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20180226-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: typedefs become type items (mp_digit is c_ulong, the anonymous
// c-note: struct is named mp_int); __attribute__ dropped; a-> field reads
// c-note: and a->dp[0] indexing are (*a).field / pointer indexing in unsafe.
extern "C" {
    fn abort() -> void;
}
type mp_digit = c_ulong;
struct mp_int { used: i32, alloc: i32, sign: i32, dp: ptr mp_digit }
fn mytest(a: ptr mp_int, b: mp_digit) -> i32 {
    unsafe {
        if ((*a).sign == 1) {
            return -1;
        }
        if ((*a).used > 1) {
            return 1;
        }
        var dp0: mp_digit = ((*a).dp)[0];
        if (dp0 > b) {
            return 1;
        }
        if (dp0 < b) {
            return -1;
        }
        return 0;
    }
}
fn main() -> i32 {
    var i2: mp_int = mp_int { used: 2, alloc: 0, sign: -1, dp: null };
    if (mytest((&i2) as ptr mp_int, 0) != 1) {
        abort();
    }
    return 0;
}
