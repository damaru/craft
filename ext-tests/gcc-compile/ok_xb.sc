// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/xb.c
// tags: portable c89 needs-libc
// c-note: K&R definitions normalized (implicit int parameters; a is
// c-note: var because the body adds into it). printf via cinclude
// c-note: stdio.h; ~0 is spelled (0 - 1).
use io = cinclude("stdio.h");
fn foo(var a: i32, b: i32) -> i32 {
    var x: c_uint = 1;
    a = a + b;
    a = a + (x as i32);
    if (a <= 0) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    io.printf("%d\n", foo(1, (0 - 1)) as c_int);
    io.printf("%d\n", foo(0, (0 - 1)) as c_int);
    io.printf("%d\n", foo((0 - 1), (0 - 1)) as c_int);
    return 0;
}
