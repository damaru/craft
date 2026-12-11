// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_no-y2k-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat; Y2K warning absence has no
// c-note: SafeC counterpart (no format checking). strftime/time.h is
// c-note: outside the supported cinclude set, so it is hand-declared
// c-note: extern "C": (char *, size_t, const char *, const struct tm *).
// c-note: struct tm is an opaque item-level struct with no fields used;
// c-note: fmt literal bound in a named const, raw_ptr as ptr const c_char.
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

const FMT: str = "%y%c%x";

fn foo(s: ptr c_char, m: usize, tp: ptr const Tm) -> void {
    strftime(s, m, raw_ptr(FMT) as ptr const c_char, tp);
}
