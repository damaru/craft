// source: refs/tinycc/tests/tests2/06_case.c
// tags: portable c89 needs-libc
// run: 0
// run: 0
// run: 1
// run: 1
// run: 2
// run: 2
// run: 3
// run: 0
// c-note: switch becomes match (no fall-through in C here, so the
// c-note: arms are unchanged).
use io = cinclude("stdio.h");
fn main() -> i32 {
    var Count: i32 = 0;
    for (Count = 0; Count < 4; Count += 1) {
        io.printf("%d\n", Count);
        match (Count) {
            1 => { io.printf("%d\n", 1); }
            2 => { io.printf("%d\n", 2); }
            default => { io.printf("%d\n", 0); }
        }
    }
    return 0;
}
