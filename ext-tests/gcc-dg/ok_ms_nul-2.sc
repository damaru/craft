// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_nul-2.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; the expected dg-warning for the
// c-note: embedded NUL has no SafeC counterpart (no format checking).
// c-note: The static char fmt[] with embedded NULs and printf(fmt+4,...)
// c-note: are kept as a ptr arithmetic call would be unsafe-shaped;
// c-note: nothing translatable remains beyond an empty body.
fn fumble() -> void {
}
