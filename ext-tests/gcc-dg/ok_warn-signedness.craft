// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/format/warn-signedness.c
// tags: portable needs-libc
// c-note: -Wformat -Wformat-signedness warning probe dropped; __builtin_printf -> io.printf
use io = cinclude("stdio.h");

fn foo(u: c_uint, i: i32, uc: c_uchar, sc: c_schar) -> void {
    io.printf("%d\n", u);
    io.printf("%u\n", i);
    io.printf("%c\n", sc);
    io.printf("%c\n", uc);
}
