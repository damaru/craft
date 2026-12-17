// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/di.c
// tags: portable c89 needs-libc
// c-note: K&R definition normalized. printf comes from cinclude
// c-note: stdio.h (implicitly declared in C). main falls off the end
// c-note: in C; a return 0 is added.

use io = cinclude("stdio.h");
fn foo(a: c_longlong, b: c_longlong) -> c_longlong {
    return a * b;
}
fn main() -> i32 {
    var a: i32 = foo(2 as c_longlong, 3 as c_longlong) as i32;
    io.printf("%d\n", a);
    return 0;
}
