// source: refs/tinycc/tests/tests2/00_assignment.c
// tags: portable c89 needs-libc
// run: 42
// run: 64
// run: 12, 34
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 0;
    a = 42;
    io.printf("%d\n", a);
    var b: i32 = 64;
    io.printf("%d\n", b);
    var c: i32 = 12;
    var d: i32 = 34;
    io.printf("%d, %d\n", c, d);
    return 0;
}
