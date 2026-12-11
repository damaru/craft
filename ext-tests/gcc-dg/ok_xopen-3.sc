// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/xopen-3.c
// tags: portable needs-libc c99
// c-note: dg-do compile -std=gnu99 -Wformat; -Wformat warning probes
// c-note: dropped. SafeC has no format checking and no preprocessor,
// c-note: so #include "format.h" is resolved by hand to a cinclude
// c-note: stdio printf; the mixed ordinary/$ operand forms are kept
// c-note: verbatim. The checker does not validate format strings
// c-note: against variadic arguments, so they type-check as written.
use io = cinclude("stdio.h");
fn foo(i: i32) -> void {
    io.printf("%d%2$d", i);
    io.printf("%d%*1$d", i, i);
    io.printf("%d%.*1$d", i, i);
}
