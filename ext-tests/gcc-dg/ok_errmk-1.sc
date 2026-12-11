// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/errmk-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; tests that format checking reports
// c-note: the undeclared u without extra tree errors. SafeC has no
// c-note: format checking and u is undeclared, so the call is kept
// c-note: with a declared c_uint in its place. #include "format.h"
// c-note: resolved by hand (only printf used).
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn foo(t: i32) -> void {
    var u: c_uint = 0;
    var r0: c_int = printf("%*d", u, t);
    return;
}
fn main() -> i32 {
    return 0;
}
