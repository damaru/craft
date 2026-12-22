// source: refs/tinycc/tests/tests2/05_array.c
// tags: portable c89 needs-libc
// run: 1
// run: 4
// run: 9
// run: 16
// run: 25
// run: 36
// run: 49
// run: 64
// run: 81
// run: 100
use io = cinclude("stdio.h");
fn main() -> i32 {
    var Count: i32 = 0;
    var Array: [10]i32 = [0, ..];
    for (Count = 1; Count <= 10; Count += 1) {
        Array[Count - 1] = Count * Count;
    }
    for (Count = 0; Count < 10; Count += 1) {
        io.printf("%d\n", Array[Count]);
    }
    return 0;
}
