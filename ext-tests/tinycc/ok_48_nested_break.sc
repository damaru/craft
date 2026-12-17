// source: refs/tinycc/tests/tests2/48_nested_break.c
// tags: portable c89 needs-libc
// run: 0
// c-note: a++ as a value is sequenced (print, then increment). Statements
// c-note: after break are unreachable in C and are dropped.
use io = cinclude("stdio.h");

fn main() -> i32 {
    var a: i32 = 0;
    while (a < 2) {
        var av: i32 = a;
        io.printf("%d", av);
        a += 1;
        break;
    }
    io.printf("\n");
    return 0;
}
