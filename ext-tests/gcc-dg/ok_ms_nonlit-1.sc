// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_nonlit-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wformat-nonliteral; the
// c-note: non-literal warning has no SafeC counterpart (no format
// c-note: checking), so the calls are kept as-is. printf via cinclude
// c-note: stdio.h; (const char*)i is i as ptr const c_char.
use io = cinclude("stdio.h");

fn foo(s: ptr c_char, i: usize) -> void {
    io.printf(i as ptr const c_char, i);
    io.printf(s, i);
}
