// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_nonlit-3.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wformat-nonliteral; the
// c-note: non-literal warning has no SafeC counterpart. strftime is
// c-note: hand-declared extern "C" (time.h outside cinclude set);
// c-note: struct tm is an opaque item-level struct.
extern "C" {
    fn strftime(s: ptr c_char, max: usize, fmt: ptr const c_char, tp: ptr const Tm) -> usize;
}

struct Tm {
    tm_sec: i32,
    tm_min: i32,
    tm_hour: i32,
    tm_mday: i32,
    tm_mon: i32,
    tm_year: i32,
    tm_wday: i32,
    tm_yday: i32,
    tm_isdst: i32,
    tm_gmtoff: c_long,
    tm_zone: ptr const c_char
}

fn foo(s: ptr c_char, m: usize, tp: ptr const Tm, fmt: ptr c_char) -> void {
    strftime(s, m, fmt, tp);
}
