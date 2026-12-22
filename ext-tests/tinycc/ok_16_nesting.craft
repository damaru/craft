// source: refs/tinycc/tests/tests2/16_nesting.c
// tags: portable c89 needs-libc
// run: 0 0 0
// run: 0 0 1
// run: 0 0 2
// run: 0 1 0
// run: 0 1 1
// run: 0 1 2
// run: 0 2 0
// run: 0 2 1
// run: 0 2 2
// run: 1 0 0
// run: 1 0 1
// run: 1 0 2
// run: 1 1 0
// run: 1 1 1
// run: 1 1 2
// run: 1 2 0
// run: 1 2 1
// run: 1 2 2
use io = cinclude("stdio.h");
fn main() -> i32 {
    var x: i32 = 0;
    var y: i32 = 0;
    var z: i32 = 0;
    for (x = 0; x < 2; x += 1) {
        for (y = 0; y < 3; y += 1) {
            for (z = 0; z < 3; z += 1) {
                io.printf("%d %d %d\n", x, y, z);
            }
        }
    }
    return 0;
}
