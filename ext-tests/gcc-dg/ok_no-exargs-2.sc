// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/no-exargs-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wno-format-extra-args; the
// c-note: $ operand warnings have no SafeC counterpart. format.h's printf
// c-note: resolved by hand to cinclude stdio.h; scanf/vscanf/vprintf are
// c-note: not in the cinclude stdio, so they are hand externs (va_list is
// c-note: ptr void). ip is int* -> ptr i32.
use io = cinclude("stdio.h");

extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
    fn vscanf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
}

fn foo(i: i32, ip: ptr i32, va: ptr void) -> void {
    io.printf("%3$d%1$d", i, i, i);
    io.printf("%2$d%1$d", i, i, i);
    vprintf("%3$d%1$d", va);
    scanf("%3$d%1$d", ip, ip, ip);
    scanf("%3$d%1$d", ip, ip, ip, i);
    scanf("%3$d%1$d", ip, i, ip);
    vscanf("%3$d%1$d", va);
}
