// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/subcc.c
// tags: portable c89 needs-libc
// c-note: dg option line dropped. K&R definitions are
// c-note: normalized to typed parameters. 0x80000000 exceeds
// c-note: the i32 literal range (E313), so the mask is
// c-note: composed arithmetically as -2147483647 - 1. printf
// c-note: and puts come from cinclude stdio.h.
use io = cinclude("stdio.h");
fn foo(a: i32, c: i32) -> i32 {
    var b: i32 = 0;
    var mask: i32 = (-2147483647 - 1);
    if ((a + c) >= 0) {
        return (a | mask);
    }
    return 0;
}
fn bar(a: i32) -> void {
    var mask2: i32 = (-2147483647 - 1);
    if ((foo(a, 10) & mask2) != 0) {
        io.printf("y");
    } else {
        io.printf("n");
    }
}
fn main() -> i32 {
    bar(0);
    bar(1);
    bar(-1);
    bar(10);
    bar(-10);
    bar(11);
    bar(-11);
    bar(2147483647);
    bar(-2147483647);
    io.puts("");
    return 0;
}