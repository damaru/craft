// source: refs/tinycc/tests/tests2/13_integer_literals.c
// tags: portable c99 needs-libc gcc-ext
// run: 24680
// run: 342391
// run: 2386092
// run: 2386092
// run: 1365
// c-note: octal 01234567 and binary 0b010101010101 are spelled in
// c-note: decimal (SafeC parses a leading 0 as decimal, TI-23).
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 24680;
    var b: i32 = 342391;
    var c: i32 = 2386092;
    var d: i32 = 2386092;
    var e: i32 = 1365;
    io.printf("%d\n", a);
    io.printf("%d\n", b);
    io.printf("%d\n", c);
    io.printf("%d\n", d);
    io.printf("%d\n", e);
    return 0;
}
