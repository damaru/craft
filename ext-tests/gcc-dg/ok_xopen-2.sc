// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/xopen-2.c
// tags: portable needs-cpp needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; dg-bogus probes dropped.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand: printf is a
// c-note: cinclude builtin via io, va_list is an opaque ptr void, and
// c-note: the __format__ attribute on vbar has no SafeC spelling so
// c-note: vbar is a declaration-only extern; its call is kept.
// c-note: The checker does not validate format strings against
// c-note: variadic arguments, so the $ operand forms type-check.
use io = cinclude("stdio.h");
extern "C" {
    fn vbar(ap: ptr void, fmt: ptr const c_char) -> void;
}
fn foo(i: i32, j: i32, va: ptr void) -> void {
    io.printf("%2$*1$c", i, j);
    io.printf("%2$*1$c %2$*1$c", i, j);
    vbar(va, "%*s");
}
