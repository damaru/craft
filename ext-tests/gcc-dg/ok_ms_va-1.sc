// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_va-1.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do compile -Wformat; the format warning (and its absence
// c-note: for va_list-typed args) has no SafeC counterpart (no format
// c-note: checking), so the call is kept as-is. void* is ptr void;
// c-note: fmt bound in a named const, passed as ptr const c_char.
use io = cinclude("stdio.h");

const FMT_D: str = "%d";

fn foo(p: ptr void) -> void {
    io.printf(raw_ptr(FMT_D) as ptr const c_char, p);
}
