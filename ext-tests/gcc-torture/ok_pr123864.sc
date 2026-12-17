// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr123864.c
// tags: portable c89 needs-libc gcc-ext
// c-note: [[gnu::noipa]] is dropped and __builtin_abort becomes abort.
// c-note: __builtin_mul_overflow_p(x, ~0U, x) is rewritten in plain
// c-note: arithmetic: with the long long result type, overflow is the
// c-note: wrapped product divided back by x differing from ~0U (guarded
// c-note: for x == 0). ~0U (4294967295) is composed from 16-bit halves to
// c-note: avoid an oversized literal, and __INT_MAX__+1/+2 are composed
// c-note: from 2147483647.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_longlong) -> c_int {
    var u: c_longlong = (65535 as c_longlong) * (65537 as c_longlong);
    var prod: c_longlong = x * u;
    if (x == 0) {
        return 0;
    }
    if (prod / x != u) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var imax: c_longlong = 2147483647 as c_longlong;
    if (foo(0) != 0) { abort(); }
    if (foo(imax + 1) != 0) { abort(); }
    if (foo(imax + 2) == 0) { abort(); }
    if (foo(-imax - 1) != 0) { abort(); }
    if (foo(-imax - 2) == 0) { abort(); }
    return 0;
}
