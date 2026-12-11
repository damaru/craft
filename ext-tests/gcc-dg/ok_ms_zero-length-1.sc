// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_zero-length-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -std=iso9899:1990 -Wformat
// c-note: -Wno-format-zero-length; the test is the ABSENCE of a
// c-note: zero-length warning, and SafeC has no format checking, so
// c-note: the plain printf("") call is kept (literal in a named const).
use io = cinclude("stdio.h");

const EMPTY: str = "";

fn foo() -> void {
    io.printf(raw_ptr(EMPTY) as ptr const c_char);
}
