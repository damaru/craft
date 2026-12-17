// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/shft.c
// tags: portable c89 needs-libc
use io = cinclude("stdio.h");
fn foo(a: i32) -> i32 {
    var b: i32 = 8;
    if ((a << b) >= 0) {
        return 1;
    }
    return a;
}
fn main() -> i32 {
    if (foo(0x00ffffff) == 1) {
        io.puts("y");
    }
    return 0;
}
