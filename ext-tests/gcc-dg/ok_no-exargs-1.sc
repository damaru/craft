// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/no-exargs-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wno-format-extra-args; the
// c-note: extra-args warning has no SafeC counterpart. format.h's printf
// c-note: resolved by hand to cinclude stdio.h; "%1$d" names i positionally,
// c-note: extra arguments kept as in the C source.
use io = cinclude("stdio.h");

fn foo(i: i32) -> void {
    io.printf("foo", i);
    io.printf("%1$d", i, i);
}
