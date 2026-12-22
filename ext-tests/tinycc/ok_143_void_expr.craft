// source: refs/tinycc/tests/tests2/143_void_expr.c
// tags: portable c89 needs-libc
// run: 0
// run: f(0)
// run: 1
// run: 2
// run: count 1
// c-note: (void)(i || (f(i), ++count)) sequenced explicitly: the
// c-note: right side runs only when i == 0 (short-circuit).
use io = cinclude("stdio.h");
fn f(x: i32) -> void {
    io.printf("f(%d)\n", x);
}
fn main() -> i32 {
    var count: i32 = 0;
    var i: i32 = 0;
    for (i = 0; i < 3; i += 1) {
        io.printf("%d\n", i);
        if (i == 0) {
            f(i);
            count += 1;
        }
    }
    io.printf("count %d\n", count);
    if (count == 1) {
        return 0;
    }
    return 1;
}
