// source: refs/tinycc/tests/tests2/19_pointer_arithmetic.c
// tags: portable c89 needs-libc
// run: 42
// run: b is not NULL
// run: c is NULL
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 42;
    var b: ptr i32 = null;
    var c: ptr i32 = null;
    b = (&a) as ptr i32;
    unsafe {
        io.printf("%d\n", *b);
    }
    if (b == null) {
        io.printf("b is NULL\n");
    } else {
        io.printf("b is not NULL\n");
    }
    if (c == null) {
        io.printf("c is NULL\n");
    } else {
        io.printf("c is not NULL\n");
    }
    return 0;
}
