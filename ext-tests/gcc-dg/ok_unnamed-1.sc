// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/unnamed-1.c
// tags: portable needs-cpp c99
// xfail: the 60-digit decimal literal exceeds every SafeC integer type (E313: bare literals default to i32 and oversized literals saturate at parse time; C gives it an extended type)
// c-note: dg-do compile with -Wformat; TItype __attribute__((mode(TI))) branch (int128) has no SafeC spelling, so the #else branch (long) is taken: TItype = c_long. Printf calls kept form-for-form; the -Wformat warnings have no SafeC analogue.
use io = cinclude("stdio.h");
fn f(x: c_long) -> void {
    io.printf("%d", x);
    io.printf("%d", 141592653589793238462643383279502884197169399375105820974944);
}
