// source: refs/tinycc/tests/tests2/45_empty_for.c
// tags: portable c89 needs-libc
// run: 1
// run: 2
// run: 3
// run: 4
// run: 5
// run: 6
// run: 7
// run: 8
// run: 9
// run: 10
// c-note: for(;;) becomes while(true) with the C break kept.
use io = cinclude("stdio.h");

fn main() -> i32 {
    var cnt: i32 = 0;
    while (true) {
        cnt += 1;
        io.printf("%d\n", cnt);
        if (cnt >= 10) {
            break;
        }
    }
    return 0;
}
