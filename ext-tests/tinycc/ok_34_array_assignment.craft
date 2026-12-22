// source: refs/tinycc/tests/tests2/34_array_assignment.c
// tags: portable c89 needs-libc gcc-ext
// run: 12 23 34 45
// run: 12 23 34 45
// c-note: b = a (array assignment extension) becomes an
// c-note: elementwise copy loop.
use io = cinclude("stdio.h");
fn main() -> i32 {
    var a: [4]i32 = [0, ..];
    a[0] = 12;
    a[1] = 23;
    a[2] = 34;
    a[3] = 45;
    io.printf("%d %d %d %d\n", a[0], a[1], a[2], a[3]);
    var b: [4]i32 = [0, ..];
    var i: i32 = 0;
    for (i = 0; i < 4; i += 1) {
        b[i] = a[i];
    }
    io.printf("%d %d %d %d\n", b[0], b[1], b[2], b[3]);
    return 0;
}
