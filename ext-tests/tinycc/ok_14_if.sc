// source: refs/tinycc/tests/tests2/14_if.c
// tags: portable c89 needs-libc
// run: a is true
// run: b is false
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 1;
    if (a != 0) {
        io.printf("a is true\n");
    } else {
        io.printf("a is false\n");
    }
    var b: i32 = 0;
    if (b != 0) {
        io.printf("b is true\n");
    } else {
        io.printf("b is false\n");
    }
    return 0;
}
