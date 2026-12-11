// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/nonlit-2.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat=2; the non-literal warning has
// c-note: no SafeC counterpart. format.h's printf resolved by hand to
// c-note: cinclude stdio.h; (const char*)i is i as ptr const c_char.
use io = cinclude("stdio.h");

fn foo(s: ptr c_char, i: usize) -> void {
    io.printf(i as ptr const c_char, i);
    io.printf(s, i);
}
