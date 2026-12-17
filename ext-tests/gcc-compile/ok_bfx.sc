// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bfx.c
// tags: portable c89 needs-libc
// c-note: implicit-int K&R definition becomes a typed i32 function;
// c-note: -c is written (0-c). printf comes from cinclude stdio.h;
// c-note: 0xf05 is written in decimal (3845). main falls off the
// c-note: end; return 0 added.
use io = cinclude("stdio.h");
fn foo(x: i32, c: i32) -> i32 {
    return x << (0 - c);
}
fn main() -> i32 {
    io.printf("%x\n", foo(3845, 0 - 4));
    return 0;
}
