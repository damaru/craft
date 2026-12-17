// source: refs/tinycc/tests/tests2/15_recursion.c
// tags: portable c89 needs-libc
// run: 1
// run: 2
// run: 6
// run: 24
// run: 120
// run: 720
// run: 5040
// run: 40320
// run: 362880
// run: 3628800
use io = cinclude("stdio.h");
fn factorial(i: i32) -> i32 {
    if (i < 2) {
        return i;
    } else {
        return i * factorial(i - 1);
    }
}
fn main() -> i32 {
    var Count: i32 = 0;
    for (Count = 1; Count <= 10; Count += 1) {
        io.printf("%d\n", factorial(Count));
    }
    return 0;
}
