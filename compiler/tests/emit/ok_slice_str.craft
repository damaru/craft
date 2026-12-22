// run: hello 5
// run: 3 33 104
use io = cinclude("stdio.h");

fn main() -> i32 {
    const s: str = "hello";
    io.printf("%s %d\n", s, s.len as i32);
    var a: [4]u8 = [104, 105, 33, 0];
    const b: []u8 = a[0..3];
    io.printf("%d %d %d\n", b.len as i32, b[2] as i32, a[0] as i32);
    return 0;
}
