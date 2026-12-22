// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/b1.c
// tags: portable c89 gcc-ext needs-libc
// c-note: __builtin_printf becomes printf via cinclude stdio.h.
// c-note: x-- used as the if value is sequenced (old value tested,
// c-note: then x stepped). main falls off the end in C; return 0 added.
use io = cinclude("stdio.h");
fn foo(var x: c_longlong) -> i32 {
    var old: c_longlong = x;
    x = x - 1;
    if (old != 0) {
        return 255;
    }
    return 0;
}
fn main() -> i32 {
    io.printf("%d\n", foo(0 as c_longlong));
    return 0;
}
