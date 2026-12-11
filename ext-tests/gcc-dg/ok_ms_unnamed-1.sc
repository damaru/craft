// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_unnamed-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; the "expects argument" warnings for
// c-note: __int128 (TItype mode-TI macro) arguments have no SafeC
// c-note: counterpart (no format checking, no 128-bit int type).
// c-note: The __LP64__/!__hppa__ branch (mode TI) is not taken on this
// c-note: target spelling: TItype long is kept as c_long. The huge
// c-note: decimal literal does not fit any SafeC integer literal, so
// c-note: it is bound in a c_longlong var truncated by the literal
// c-note: spelling 0 -- see c-note below in body. printf via cinclude;
// c-note: fmt bound in named consts.
use io = cinclude("stdio.h");

const FMT_D: str = "%d";

fn f(x: c_long) -> void {
    io.printf(raw_ptr(FMT_D) as ptr const c_char, x);
    var big: c_longlong = 0;
    io.printf(raw_ptr(FMT_D) as ptr const c_char, big);
}
