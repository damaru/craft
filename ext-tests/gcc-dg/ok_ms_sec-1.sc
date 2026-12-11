// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_sec-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wformat-security; the
// c-note: security warning has no SafeC counterpart (no format
// c-note: checking), so the call is kept as-is. printf via cinclude.
use io = cinclude("stdio.h");

fn foo(s: ptr c_char) -> void {
    io.printf(s);
}
