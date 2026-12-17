// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/loop-1.c
// tags: portable c89 needs-libc
// c-note: K&R foo gets i32 types and a void return (its value is discarded);
// c-note: bar is declared extern "C", putchar comes from cinclude stdio.h.
// c-note: while ((a -= 1) != -1) is sequenced as a decrement before the loop
// c-note: and one per iteration. main's implicit return becomes return 0.
use io = cinclude("stdio.h");
extern "C" {
    fn bar(v: i32) -> void;
}
fn foo(var a: i32) -> void {
    a -= 1;
    while (a != -1) {
        bar(270000);
        a -= 1;
    }
    io.putchar('\n' as c_int);
}
fn main() -> i32 {
    foo(5);
    return 0;
}
