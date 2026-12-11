// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/nonlit-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wformat-nonliteral; the
// c-note: non-literal warning has no SafeC counterpart. format.h's printf
// c-note: resolved by hand to cinclude stdio.h; (const char*)i is i as
// c-note: ptr const c_char.
use io = cinclude("stdio.h");

fn foo(s: ptr c_char, i: usize) -> void {
    io.printf(i as ptr const c_char, i);
    io.printf(s, i);
}
