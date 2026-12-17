// source: refs/tinycc/tests/tests2/38_multiple_array_index.c
// tags: portable c89 needs-libc
// run: x=0: 1 2 3 4
// run: x=1: 5 6 7 8
// run: x=2: 9 10 11 12
// run: x=3: 13 14 15 16 
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: [4][4]i32 = [[0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0], [0, 0, 0, 0]];
    var b: i32 = 0;
    var x: i32 = 0;
    var y: i32 = 0;
    for (x = 0; x < 4; x += 1) {
        for (y = 0; y < 4; y += 1) {
            b += 1;
            a[x][y] = b;
        }
    }
    for (x = 0; x < 4; x += 1) {
        io.printf("x=%d: ", x);
        for (y = 0; y < 4; y += 1) {
            io.printf("%d ", a[x][y]);
        }
        io.printf("\n");
    }
    return 0;
}
