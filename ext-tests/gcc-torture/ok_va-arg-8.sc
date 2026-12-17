// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/va-arg-8.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the #if __LONG_LONG_MAX__ == 9223372036854775807LL branch is
// c-note: taken (LP64), so the debug/main definitions are kept and
// c-note: the empty main is dropped; -fgnu89-inline is dropped.
// c-note: va_arg has no SafeC equivalent, so debug takes the two
// c-note: trailing arguments concretely (int 10 and the long long
// c-note: 0x123400005678LL, via a u64 wrapper fn ll).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn ll(x: u64) -> c_longlong {
    return x as c_longlong;
}
fn debug(i1: i32, i2: i32, i3: i32, i4: i32, i5: i32, i6: i32, i7: i32, i8: i32, i9: i32, v0: i32, v1: c_longlong) -> void {
    if (v0 != 10) {
        abort();
    }
    if (v1 != ll(0x123400005678)) {
        abort();
    }
    return;
}
fn main() -> i32 {
    debug(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, ll(0x123400005678));
    exit(0);
    return 0;
}
