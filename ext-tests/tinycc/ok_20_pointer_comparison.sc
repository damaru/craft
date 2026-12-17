// source: refs/tinycc/tests/tests2/20_pointer_comparison.c
// tags: portable c89 needs-libc
// run: 12
// run: 34
// run: 0
// run: 1
// run: 1
// run: 0
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 12;
    var b: i32 = 34;
    var d: ptr i32 = null;
    var e: ptr i32 = null;
    d = (&a) as ptr i32;
    e = (&b) as ptr i32;
    unsafe {
        io.printf("%d\n", *d);
        io.printf("%d\n", *e);
        io.printf("%d\n", (d == e) as i32);
        io.printf("%d\n", (d != e) as i32);
    }
    d = e;
    unsafe {
        io.printf("%d\n", (d == e) as i32);
        io.printf("%d\n", (d != e) as i32);
    }
    return 0;
}
