// source: refs/tinycc/tests/tests2/09_do_while.c
// tags: portable c89 needs-libc
// run: 1
// run: 1
// run: 2
// run: 3
// run: 5
// run: 8
// run: 13
// run: 21
// run: 34
// run: 55
// run: 89
// c-note: do-while becomes while(true) with a break at the end
// c-note: when the condition fails.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: i32 = 1;
    var p: i32 = 0;
    var t: i32 = 0;
    while (true) {
        io.printf("%d\n", a);
        t = a;
        a = t + p;
        p = t;
        if (!(a < 100)) {
            break;
        }
    }
    return 0;
}
