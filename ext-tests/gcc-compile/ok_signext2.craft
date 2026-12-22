// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/signext2.c
// tags: portable c89 needs-libc
// c-note: dg option line dropped. K&R foo is normalized to a
// c-note: typed parameter; printf comes from cinclude stdio.h.
// c-note: main falls off the end in C, so return 0 is added.
use io = cinclude("stdio.h");
fn foo(a: i32) -> c_longlong {
    return a as c_longlong;
}
fn main() -> i32 {
    var v: i32 = ((foo(-1) >> (32 as c_longlong)) as i32);
    io.printf("%d\n", v);
    return 0;
}