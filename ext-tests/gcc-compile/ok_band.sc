// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/band.c
// tags: portable c89 needs-libc
// c-note: implicit-int K&R definitions become typed i32 functions
// c-note: returning 1/0 for the boolean result. puts comes from
// cinclude stdio.h. main falls off the end; return 0 added.
use io = cinclude("stdio.h");
fn foo(a: i32) -> i32 {
    if ((a & (1 << 31)) != 0) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(0) != 0) {
        io.puts("foo");
    } else {
        io.puts("bar");
    }
    if (foo(0 - 1) != 0) {
        io.puts("foo");
    } else {
        io.puts("bar");
    }
    return 0;
}
