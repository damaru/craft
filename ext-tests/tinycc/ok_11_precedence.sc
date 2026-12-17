// source: refs/tinycc/tests/tests2/11_precedence.c
// tags: portable c89 needs-libc
// run: 134
// run: 134
// run: 0
// run: 1
// run: 1
// run: 1
// run: 1
// run: 46
// run: 1, 0
// run: 0, 1
// run: 1
// run: 1916
// run: 1916
// run: 64
// run: 4
// c-note: The extern printf decl becomes cinclude stdio.h. Integer
// c-note: logicals become != 0 tests with the bool result cast as i32,
// c-note: bitwise/logical precedence is fully parenthesised, and
// c-note: (y = c + d) is sequenced into an assignment then a print.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 12;
    var b: i32 = 34;
    var c: i32 = 56;
    var d: i32 = 78;
    var e: i32 = 0;
    var f: i32 = 1;
    var x: i32 = 0;
    var y: i32 = 0;
    io.printf("%d\n", c + d);
    y = c + d;
    io.printf("%d\n", y);
    io.printf("%d\n", ((e != 0) || ((e != 0) && (f != 0))) as i32);
    io.printf("%d\n", ((e != 0) || ((f != 0) && (f != 0))) as i32);
    io.printf("%d\n", (((e != 0) && (e != 0)) || (f != 0)) as i32);
    io.printf("%d\n", (((e != 0) && (f != 0)) || (f != 0)) as i32);
    io.printf("%d\n", ((a != 0) && ((f | f) != 0)) as i32);
    io.printf("%d\n", a | (b ^ (c & d)));
    io.printf("%d, %d\n", (a == a) as i32, (a == b) as i32);
    io.printf("%d, %d\n", (a != a) as i32, (a != b) as i32);
    io.printf("%d\n", ((a != b) && (c != d)) as i32);
    io.printf("%d\n", a + ((b * c) / f));
    io.printf("%d\n", a + ((b * c) / f));
    io.printf("%d\n", 4 << 4);
    io.printf("%d\n", 64 >> 4);
    return 0;
}
