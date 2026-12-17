// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/loop386.c
// tags: portable c89 needs-libc
// c-note: the do-while becomes while (true) with a break test; the unused
// c-note: p array is dropped (unobservable); puts/printf come from cinclude
// c-note: stdio.h. foo falls off the end in C, so it returns 0.
use io = cinclude("stdio.h");
fn foo(var a: i32) -> i32 {
    while (true) {
        io.puts("a");
        a -= 1;
        if (a == 0) {
            break;
        }
    }
    return 0;
}
fn main() -> i32 {
    io.printf("%d\n", foo(3));
    return 0;
}
