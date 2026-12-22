// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xpp.c
// tags: portable c89 needs-libc
// c-note: K&R parameter normalized to a typed i32 fn parameter and
// c-note: declared var because the body increments it (a++ sequenced
// c-note: as a += 1). The implicit-int main becomes fn main() -> i32
// c-note: with an explicit return 0, and printf is declared via
// c-note: cinclude.
use io = cinclude("stdio.h");

fn foo(var a: i32) -> i32 {
    a += 1;
    if (a < 10) { return 1; }
    return a;
}

fn main() -> i32 {
    io.printf("%d\n", foo((1 << 31) - 1));
    return 0;
}
