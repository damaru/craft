// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_no-exargs-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wno-format-extra-args;
// c-note: $-operand warnings have no SafeC counterpart (no format
// c-note: checking), so the plain calls are kept. printf via cinclude
// c-note: stdio.h (which has no scanf item: E200), scanf/vprintf/vscanf
// c-note: hand-declared extern "C" (va_list is ptr void); literals bound
// c-note: in named consts, raw_ptr(...) as ptr const c_char.
use io = cinclude("stdio.h");

extern "C" {
    fn scanf(fmt: ptr const c_char, ...) -> c_int;
    fn vprintf(fmt: ptr const c_char, ap: ptr void) -> c_int;
    fn vscanf(fmt: ptr const c_char, ap: ptr void) -> c_int;
}

const FMT_31: str = "%3$d%1$d";
const FMT_21: str = "%2$d%1$d";

fn foo(i: i32, ip: ptr i32, va: ptr void) -> void {
    io.printf(raw_ptr(FMT_31) as ptr const c_char, i, i, i);
    io.printf(raw_ptr(FMT_21) as ptr const c_char, i, i, i);
    vprintf(raw_ptr(FMT_31) as ptr const c_char, va);
    scanf(raw_ptr(FMT_31) as ptr const c_char, ip, ip, ip);
    scanf(raw_ptr(FMT_31) as ptr const c_char, ip, ip, ip, i);
    scanf(raw_ptr(FMT_31) as ptr const c_char, ip, i, ip);
    vscanf(raw_ptr(FMT_31) as ptr const c_char, va);
}
