// source: refs/tinycc/tests/tests2/27_sizeof.c
// tags: portable c89 needs-libc
// run: 1
// run: 4
// run: 8
// run: 4
// c-note: sizeof(expr) becomes sizeof(typeof(expr)); !a promotes
// c-note: to int in C, so sizeof(i32) is used for sizeof(!a).
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: c_char = 0 as c_char;
    var b: c_short = 0 as c_short;
    var c: f64 = 0.0;
    io.printf("%d\n", sizeof(typeof(a)) as i32);
    io.printf("%d\n", sizeof(typeof(b)) as i32);
    io.printf("%d\n", sizeof(typeof(c)) as i32);
    io.printf("%d\n", sizeof(i32) as i32);
    return 0;
}
