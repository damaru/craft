// source: refs/tinycc/tests/tests2/12_hashdefine.c
// tags: portable c89 needs-libc needs-cpp
// run: 12
// run: 12, 24, 36
// c-note: #define FRED becomes a const and the BLOGGS macro becomes
// c-note: a plain fn.
use io = cinclude("stdio.h");
const FRED: i32 = 12;
fn BLOGGS(x: i32) -> i32 {
    return 12 * x;
}
fn main() -> i32 {
    io.printf("%d\n", FRED);
    io.printf("%d, %d, %d\n", BLOGGS(1), BLOGGS(2), BLOGGS(3));
    return 0;
}
