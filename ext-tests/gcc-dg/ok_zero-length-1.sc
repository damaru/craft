// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/zero-length-1.c
// tags: portable needs-libc c90 c17
// c-note: dg-do compile -std=iso9899:1990 -pedantic -Wformat
// c-note: -Wno-format-zero-length; the warning probe is dropped.
// c-note: SafeC has no format checking and no preprocessor, so
// c-note: #include "format.h" is resolved by hand to a cinclude
// c-note: stdio printf; the zero-length format is kept as written.
use io = cinclude("stdio.h");
fn foo() -> void {
    io.printf("");
}
