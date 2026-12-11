// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/ms_no-exargs-1.c
// tags: portable needs-cpp c99 needs-libc
// c-note: dg-do compile -std=gnu99 -Wformat -Wno-format-extra-args;
// c-note: this test exercises the absence of a warning, and SafeC
// c-note: has no format checking at all, so the plain printf calls
// c-note: (stdio via cinclude, literals in named consts) are kept.
use io = cinclude("stdio.h");

const FMT_FOO: str = "foo";
const FMT_POS: str = "%1$d";

fn foo(i: i32) -> void {
    io.printf(raw_ptr(FMT_FOO) as ptr const c_char, i);
    io.printf(raw_ptr(FMT_POS) as ptr const c_char, i, i);
}
