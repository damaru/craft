// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_nul-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat -Wno-format-contains-nul; the test is
// c-note: the ABSENCE of an embedded-NUL warning, and SafeC has no
// c-note: format checking, so there is no call to translate. The
// c-note: static char fmt[] with embedded NULs and printf(fmt+4,...)
// c-note: are dropped rather than inventing code; nothing remains.
fn foo() -> void {
}
