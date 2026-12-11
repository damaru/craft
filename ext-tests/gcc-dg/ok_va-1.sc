// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/va-1.c
// tags: portable needs-libc
// c-note: -Wformat warning probe dropped; format.h include resolved to stdio printf; mismatched %d/void* kept form-for-form
use io = cinclude("stdio.h");

fn foo(p: ptr void) -> void {
    io.printf("%d", p);
}
