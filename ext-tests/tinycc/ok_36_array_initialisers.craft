// source: refs/tinycc/tests/tests2/36_array_initialisers.c
// tags: portable c89 needs-libc
// run: 0: 12
// run: 1: 34
// run: 2: 56
// run: 3: 78
// run: 4: 90
// run: 5: 123
// run: 6: 456
// run: 7: 789
// run: 8: 8642
// run: 9: 9753
// run: 0: 12
// run: 1: 34
// run: 2: 56
// run: 3: 78
// run: 4: 90
// run: 5: 123
// run: 6: 456
// run: 7: 789
// run: 8: 8642
// run: 9: 9753
// run: 0: 12
// run: 1: 34
// run: 2: 0
// run: 3: 0
// run: 4: 0
// run: 5: 0
// run: 6: 0
// run: 7: 0
// run: 8: 0
// run: 9: 0
use io = cinclude("stdio.h");
var Array3: [10]i32 = [12, 34, 0, 0, 0, 0, 0, 0, 0, 0];
fn main() -> i32 {
    var Count: i32 = 0;
    var Array: [10]i32 = [12, 34, 56, 78, 90, 123, 456, 789, 8642, 9753];
    for (Count = 0; Count < 10; Count += 1) {
        io.printf("%d: %d\n", Count, Array[Count]);
    }
    var Array2: [10]i32 = [12, 34, 56, 78, 90, 123, 456, 789, 8642, 9753];
    for (Count = 0; Count < 10; Count += 1) {
        io.printf("%d: %d\n", Count, Array2[Count]);
    }
    unsafe {
        for (Count = 0; Count < 10; Count += 1) {
            io.printf("%d: %d\n", Count, Array3[Count]);
        }
    }
    return 0;
}
